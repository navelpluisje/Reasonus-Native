/*
** reaper_csurf
** FaderPort V2 support
** Copyright (C) 2007-2008 Cockos Incorporated
** License: LGPL.
*/

#include <string>
#include <vector>
#include <array>
#include <reaper_plugin.h>
// ReSharper disable once CppUnusedIncludeDirective
#include <WDL/wdltypes.h> // might be unnecessary in future
#include <reaper_plugin_functions.h>
#include "../controls/csurf_button.hpp"
#include "../shared/csurf.h"
#include "../shared/csurf_api.hpp"
#include "../shared/csurf_transport_manager.hpp"
#include "../shared/csurf_utils.hpp"
#include "../shared/csurf_daw.hpp"
#include "../shared/csurf_reasonus_settings.hpp"
#include "../shared/csurf_midi_hotplug.hpp"
#include "../shared/csurf_midi_out_proxy.hpp"
#include "../shared/csurf_midi_watcher.hpp"
#include "csurf_fp_v2_session_manager.cpp"
#include "csurf_fp_v2_track_manager.hpp"
#include "csurf_fp_v2_automation_manager.cpp"
#include "csurf_fp_v2_general_control_manager.cpp"
#include "csurf_fp_v2_navigator.hpp"
#include "csurf_fp_v2_ui_init.hpp"
#include "../i18n/i18n.hpp"

extern HWND g_hwnd;
extern REAPER_PLUGIN_HINSTANCE g_hInst;
ReaSonusSettings *ReaSonusSettings::instanceV2Ptr = nullptr;

class CSurf_FaderPortV2 : public IReaperControlSurface, ReaSonusMidiHotplug::Host {
    int m_midi_in_dev, m_midi_out_dev;
    // The managers below are handed this proxy once and keep it for good; the
    // real device behind it is swapped as the FaderPort comes and goes.
    CSurf_MidiOutProxy *m_midiout_proxy;
    midi_Output *m_midiout;
    midi_Input *m_midiin;
    ReaSonusMidiHotplug *hotplug;
    uint32_t hardware_generation;

    CSurf_Context *context;
    CSurf_FP_V2_SessionManager *sessionManager;
    CSurf_FP_V2_Navigator *trackNavigator;
    CSurf_FP_V2_TrackManager *trackManager;
    CSurf_TransportManager *transportManager = nullptr;
    CSurf_FP_V2_AutomationManager *automationManager;
    CSurf_FP_V2_GeneralControlManager *generalControlManager;
    ReaSonusApi *reasonusApi;

    DWORD surface_update_lastrun;
    DWORD surface_update_keepalive;
    DWORD surface_update_settings_check;

    I18n *i18n = I18n::GetInstance();
    ReaSonusSettings *settings = ReaSonusSettings::GetInstance(FP_V2);

    char configtmp[1024];

    void OnMIDIEvent(const MIDI_event_t *evt) const {
        /**
         * Fader values
         */
        if (evt->midi_message[0] == FADER_1) {
            trackManager->HandleFaderMove(evt->midi_message[2], evt->midi_message[1]);
        }

        /**
         * ENCODERS
         */
        else if (evt->midi_message[0] == MIDI_MESSAGE_ENCODER) {
            if (evt->midi_message[1] == ENCODER_PAN) {
                sessionManager->HandleSessionNavEncoderChange(evt->midi_message[2]);
            }
        }

        /**
         * BUTTONS
         */
        else if (evt->midi_message[0] == MIDI_MESSAGE_BUTTON) {
            /**
             * Fader Touch
             */
            if (evt->midi_message[1] == FADER_TOUCH_1) {
                trackManager->HandleFaderTouch(evt->midi_message[2]);
                trackNavigator->SetIsTouched(evt->midi_message[2] > 0);
            }

            /**
             * Track Mute Buttons
             */
            else if (evt->midi_message[1] == BTN_MUTE_1) {
                trackManager->HandleMuteClick(1, evt->midi_message[2]);
            }
            /**
             * Track Solo Buttons
             */
            else if (evt->midi_message[1] == BTN_SOLO_1) {
                trackManager->HandleSoloClick(1, evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_ARM) {
                trackManager->HandleArmClick(1, evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_BYPASS) {
                trackManager->HandleBypassClick(1, evt->midi_message[2]);
            }

            /**
             * Transport Buttons
             */
            else if (evt->midi_message[1] == BTN_PLAY) {
                transportManager->HandlePlayButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_STOP) {
                transportManager->HandleStopButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_RECORD) {
                transportManager->HandleRecordButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_REWIND) {
                transportManager->HandleRewindButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_FORWARD) {
                transportManager->HandleForwardButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_LOOP) {
                transportManager->HandleRepeatButton(evt->midi_message[2]);
            }

            /**
             * Footswitch
             */
            else if (evt->midi_message[1] == BTN_FOOTSWITCH) {
                transportManager->HandleFootSwitchClick(evt->midi_message[2]);
            }

            /**
             * General Control Management
             */
            else if (evt->midi_message[1] == BTN_SHIFT_LEFT) {
                generalControlManager->HandleShiftButton(evt->midi_message[2]);
                sessionManager->Refresh();
            }

            /**
             * Automation Management
             */
            else if (evt->midi_message[1] == BTN_TOUCH) {
                automationManager->HandleTouchButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_WRITE) {
                automationManager->HandleWriteButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_READ) {
                automationManager->HandleReadButton(evt->midi_message[2]);
            }

            /**
             * Session Manager Buttons
             */
            else if (evt->midi_message[1] == BTN_LINK) {
                sessionManager->HandleLinkButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_PAN) {
                sessionManager->HandlePanButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_CHANNEL) {
                sessionManager->HandleChannelButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_ZOOM) {
                // sessionManager->HandleZoomButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_SCROLL) {
                sessionManager->HandleScrollButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_MASTER) {
                sessionManager->HandleMasterButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_CLICK) {
                sessionManager->HandleClickButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_SECTION) {
                sessionManager->HandleSectionButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_MARKER) {
                sessionManager->HandleMarkerButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_NEXT) {
                sessionManager->HandleNextButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == BTN_PREV) {
                sessionManager->HandlePrevButton(evt->midi_message[2]);
            } else if (evt->midi_message[1] == ENCODER_CLICK_PAN) {
                sessionManager->HandleEncoderClick(evt->midi_message[2]);
            }
        }
    }

    // Puts the FaderPort into the mode the surface drives it in.
    void SendDeviceInit() const {
        if (!m_midiout_proxy->HasOutput()) {
            return;
        }
        m_midiout_proxy->Send(0xb0, 0x00, 0x06, -1);
        m_midiout_proxy->Send(0xb0, 0x20, 0x27, -1);
    }

    void updateSettings() const {
        i18n->SetLanguage(DAW::GetExtState(EXT_STATE_KEY_UI_LANGUAGE, "en-US"));
        settings->UpdateSettings();
    }

public:
    CSurf_FaderPortV2(const int indev, const int outdev, int *errStats) {
        (void) indev;
        (void) outdev;

        /**
         * First we check if we have the ini file. If not we create it with default values
         */
        if (std::string(GIT_VERSION).compare(DAW::GetExtState(EXT_STATE_KEY_VERSION, "")) != 0) {
            DAW::SetExtState(EXT_STATE_KEY_VERSION, GIT_VERSION, true);
            I18n::checkLocalesFiles();
        }

        m_midi_in_dev = settings->GetMidiInput();
        m_midi_out_dev = settings->GetMidiOutput();

        surface_update_lastrun = 0;
        surface_update_keepalive = 0;
        surface_update_settings_check = 0;

        // create midi hardware access
        m_midiout_proxy = new CSurf_MidiOutProxy();
        m_midiout = m_midiout_proxy;
        m_midiin = m_midi_in_dev >= 0 ? CreateMIDIInput(m_midi_in_dev) : nullptr;
        if (m_midi_out_dev >= 0) {
            m_midiout_proxy->SetOutput(CreateMIDIOutput(m_midi_out_dev, false, nullptr));
        }

        context = new CSurf_Context(1);
        updateSettings();

        trackNavigator = new CSurf_FP_V2_Navigator(context);
        generalControlManager = new CSurf_FP_V2_GeneralControlManager(context, trackNavigator, m_midiout);
        sessionManager = new CSurf_FP_V2_SessionManager(context, trackNavigator, m_midiout);
        trackManager = new CSurf_FP_V2_TrackManager(context, trackNavigator, m_midiout);
        transportManager = new CSurf_TransportManager(context, m_midiout);
        automationManager = new CSurf_FP_V2_AutomationManager(context, trackNavigator, m_midiout);
        reasonusApi = new ReaSonusApi(context, transportManager, nullptr, nullptr);

        if (errStats) {
            if (m_midi_in_dev >= 0 && !m_midiin) {
                *errStats |= 1;
            }

            if (m_midi_out_dev >= 0 && !m_midiout_proxy->HasOutput()) {
                *errStats |= 2;
            }
        }

        if (m_midiin != nullptr) {
            m_midiin->start();
        }

        SendDeviceInit();

        // A FaderPort switched on after REAPER started is not in REAPER's device
        // list yet, so the watchdog makes REAPER look again and then reopens the
        // ports. Without CoreMIDI notifications there is nothing to react to, so
        // it rescans on a slow cadence instead, and only while the surface is dark.
        ReaSonusMidiWatcher::Start();
        hardware_generation = ReaSonusMidiWatcher::Generation();
        hotplug = new ReaSonusMidiHotplug(
            *this,
            ReaSonusMidiHotplug::Timing{1000, 1500, ReaSonusMidiWatcher::Available() ? 0u : 3000u}
        );
    }

    ~CSurf_FaderPortV2() override {
        if (m_midiout != nullptr) {
            for (int x = 0; x < 0x30; x++) // lights out
                m_midiout->Send(0xa0, x, 0x00, -1);

            Sleep(5);
        }

        delete hotplug;
        // Destroys the proxy, which destroys the device behind it.
        DELETE_ASYNC(m_midiout);
        DELETE_ASYNC(m_midiin);
    }

    const char *GetTypeString() override {
        return "REASONUS_FADERPORT_V2";
    }

    const char *GetDescString() override {
        snprintf(configtmp, 100, "ReaSonus FaderPort V2 (dev %d, %d)", m_midi_in_dev, m_midi_out_dev);
        return configtmp;
    }

    // string of configuration data
    const char *GetConfigString() override {
        snprintf(configtmp, 100, "0 0 %d %d", m_midi_in_dev, m_midi_out_dev);

        return configtmp;
    }

    void CloseNoReset() override {
        // Only the device goes; the proxy outlives it, because every manager
        // still holds a pointer to it.
        m_midiout_proxy->SetOutput(nullptr);
        DELETE_ASYNC(m_midiin);
        m_midiin = nullptr;
    }

    bool GetTouchState(MediaTrack *media_track, const int is_pan) override {
        return trackNavigator->IsTrackTouched(media_track, is_pan);
    }

    void Run() override {
        const DWORD run_now = GetTickCount();
        const uint32_t generation = ReaSonusMidiWatcher::Generation();
        if (generation != hardware_generation) {
            hardware_generation = generation;
            hotplug->HardwareChanged(run_now);
        }
        hotplug->Run(run_now);

        if (m_midiin != nullptr) {
            m_midiin->SwapBufsPrecise(GetTickCount(), 0.0);
            int l = 0;
            MIDI_eventlist *list = m_midiin->GetReadBuf();
            MIDI_event_t *evts;

            while ((evts = list->EnumItems(&l))) {
                OnMIDIEvent(evts);
            }
        }

        if (m_midiout_proxy->HasOutput()) {
            const DWORD now = run_now;
            if (now - surface_update_lastrun >= 10) {
                trackManager->UpdateTrack();
                generalControlManager->Update();
                sessionManager->Update();
                transportManager->Update();
                automationManager->Update();

                surface_update_lastrun = now;
            }

            if (now - surface_update_keepalive >= 990) {
                surface_update_keepalive = now;
                m_midiout->Send(0xa0, 0x00, 0x00, -1);
            }

            /**
             * every 1500 ms we check if the settings have been saved.
             * If so, we updet the settings in the context
             *
             */
            if (now - surface_update_settings_check >= 1500) {
                surface_update_settings_check = now;
                const std::string is_saved = DAW::GetExtState(EXT_STATE_KEY_SAVED_SETTINGS, "");

                if (is_saved.compare(EXT_STATE_VALUE_TRUE) == 0) {
                    updateSettings();
                    DAW::SetExtState(EXT_STATE_KEY_SAVED_SETTINGS, EXT_STATE_VALUE_FALSE, false);
                }
            }
            reasonusApi->HandleApi(FP_V2);
        }
    }

    /**
     * ReaSonusMidiHotplug::Host. Keeps the surface's ports in step with the
     * hardware. A device index of -1 means "not configured", which counts as
     * satisfied so the watchdog does not chase a port nobody asked for.
     */
    bool DevicesPresent() override {
        char name[512];

        if (m_midi_in_dev >= 0) {
            name[0] = 0;
            if (!GetMIDIInputName(m_midi_in_dev, name, sizeof(name))) {
                return false;
            }
        }

        if (m_midi_out_dev >= 0) {
            name[0] = 0;
            if (!GetMIDIOutputName(m_midi_out_dev, name, sizeof(name))) {
                return false;
            }
        }

        return true;
    }

    bool Connected() override {
        return (m_midi_in_dev < 0 || m_midiin != nullptr)
               && (m_midi_out_dev < 0 || m_midiout_proxy->HasOutput());
    }

    void Disconnect() override {
        if (m_midiin != nullptr) {
            m_midiin->stop();
            DELETE_ASYNC(m_midiin);
            m_midiin = nullptr;
        }
        m_midiout_proxy->SetOutput(nullptr);
    }

    bool Connect() override {
        if (m_midi_in_dev >= 0 && m_midiin == nullptr) {
            m_midiin = CreateMIDIInput(m_midi_in_dev);
            if (m_midiin != nullptr) {
                m_midiin->start();
            }
        }

        if (m_midi_out_dev >= 0 && !m_midiout_proxy->HasOutput()) {
            m_midiout_proxy->SetOutput(CreateMIDIOutput(m_midi_out_dev, false, nullptr));
            if (m_midiout_proxy->HasOutput()) {
                // A FaderPort forgets everything when it loses power, and the
                // controls only resend values that changed, so put the device
                // back into the state the managers believe it is in. Anything
                // that moved meanwhile is corrected by the next Run().
                SendDeviceInit();
                m_midiout_proxy->ReplayState();
            }
        }

        return Connected();
    }

    void RequestRescan() override {
        midi_reinit();
    }

    void SetPlayState(bool, bool, bool) override {
        if (transportManager) transportManager->HandlePlayStateChange();
    }

    void SetTrackListChange() override {
        trackNavigator->UpdateOffset();
    }

    void OnTrackSelection(MediaTrack *media_track) override {
        const int track_index = stoi(DAW::GetTrackIndex(media_track));

        // Master track returns -1. Do not do anyting right now
        if (track_index < 0) {
            return;
        }

        if (!settings->GetControlHiddenTracks() && DAW::IsTrackVisible(media_track)) {
            trackNavigator->SetOffsetByTrack(media_track);
        } else if (settings->GetControlHiddenTracks()) {
            trackNavigator->SetOffset(track_index - 1);
        }
    }

    int Extended(const int call, void *param1, void *param2, void *param3) override {
        (void) param1;
        (void) param2;
        (void) param3;

        if (call == CSURF_EXT_SUPPORTS_EXTENDED_TOUCH) {
            return 1;
        }

        return 1;
    }
};

static IReaperControlSurface *createFuncV2(const char *type_string, const char *configString, int *errStats) {
    (void) type_string;
    std::array<int, 4> parms = {};
    parseParms(configString, parms);

    return new CSurf_FaderPortV2(parms[2], parms[3], errStats);
}

reaper_csurf_reg_t csurf_faderport_v2_reg = {
    "REASONUS_FADERPORT_V2",
    "ReaSonus FaderPort V2",
    createFuncV2,
    CSURF_FP_V2_UI_INIT::CreateInitDialog,
};
