#ifndef CSURF_FP_8_SESSION_MANAGER_C_
#define CSURF_FP_8_SESSION_MANAGER_C_

#include "csurf_fp_8_navigator.hpp"
#include "../controls/csurf_button.hpp"
#include "../shared/csurf_faderport_ui_imgui_utils.hpp"
#include "../shared/csurf_reasonus_settings.hpp"
#include "../shared/csurf_session_manager_actions.hpp"
#include "../ui/windows/csurf_ui_fp_8_control_panel.hpp"

enum SessionTypes {
    Channel,
    Zoom,
    Scroll,
    Bank,
    Master,
    Click,
    Section,
    Marker,
};

constexpr int TO_FUNCTION = 8;

class CSurf_FP_8_SessionManager {
    CSurf_Context *context;
    CSurf_FP_8_Navigator *trackNavigator;
    SessionTypes session_type = Channel;

    ReaSonusSettings *settings = ReaSonusSettings::GetInstance(FP_8);

    CSurf_Button *channelButton;
    CSurf_Button *zoomButton;
    CSurf_Button *scrollButton;
    CSurf_Button *bankButton;
    CSurf_Button *masterButton;
    CSurf_Button *clickButton;
    CSurf_Button *sectionButton;
    CSurf_Button *markerButton;
    CSurf_Button *prevButton;
    CSurf_Button *nextButton;

protected:
    void SetButtonValues(const bool force = false) const {
        // With shift engaged, blink the selected button
        const Btn_Value valueOn = context->GetShiftLeft() && !settings->GetControlHiddenTracks()
                                      ? BTN_VALUE_BLINK
                                      : BTN_VALUE_ON;

        channelButton->SetValue(session_type == Channel ? valueOn : BTN_VALUE_OFF, force);
        zoomButton->SetValue(session_type == Zoom ? valueOn : BTN_VALUE_OFF, force);
        scrollButton->SetValue(session_type == Scroll ? valueOn : BTN_VALUE_OFF, force);
        bankButton->SetValue(session_type == Bank ? valueOn : BTN_VALUE_OFF, force);
        masterButton->SetValue(context->GetMasterFaderMode() || session_type == Master ? valueOn : BTN_VALUE_OFF,
                               force);
        clickButton->SetValue(session_type == Click ? valueOn : BTN_VALUE_OFF, force);
        sectionButton->SetValue(session_type == Section ? valueOn : BTN_VALUE_OFF, force);
        markerButton->SetValue(session_type == Marker ? valueOn : BTN_VALUE_OFF, force);
    }

    void handleFunctionKey(const std::string &key) const {
        const std::string actionId = settings->GetFunction(key, FUNCTION_DEFAULT);
        if (actionId == "0") {
            const int result = ShowMessageBox(
                "There is no action assigned to this function.\nDo you want to assign an action?", "No action assigned",
                1
            );

            if (result == 1) {
                if (!ReaSonus8ControlPanel::control_panel_open) {
                    ToggleFP8ControlPanel(ReaSonus8ControlPanel::FUNCTIONS_PAGE);
                }
            }
            return;
        }

        if (isInteger(actionId)) {
            Main_OnCommandAsyncEx(stoi(actionId), 0, nullptr);
        } else {
            Main_OnCommandStringEx(actionId, 0, nullptr);
        }
    }

public:
    CSurf_FP_8_SessionManager(
        CSurf_Context *context,
        CSurf_FP_8_Navigator *trackNavigator,
        midi_Output *m_midiout
    ) : context(context), trackNavigator(trackNavigator) {
        channelButton = new CSurf_Button(BTN_CHANNEL, BTN_VALUE_ON, m_midiout);
        zoomButton = new CSurf_Button(BTN_ZOOM, BTN_VALUE_OFF, m_midiout);
        scrollButton = new CSurf_Button(BTN_SCROLL, BTN_VALUE_OFF, m_midiout);
        bankButton = new CSurf_Button(BTN_BANK, BTN_VALUE_OFF, m_midiout);
        masterButton = new CSurf_Button(BTN_MASTER, BTN_VALUE_OFF, m_midiout);
        clickButton = new CSurf_Button(BTN_CLICK, BTN_VALUE_OFF, m_midiout);
        sectionButton = new CSurf_Button(BTN_SECTION, BTN_VALUE_OFF, m_midiout);
        markerButton = new CSurf_Button(BTN_MARKER, BTN_VALUE_OFF, m_midiout);
        prevButton = new CSurf_Button(BTN_PREV, BTN_VALUE_OFF, m_midiout);
        nextButton = new CSurf_Button(BTN_NEXT, BTN_VALUE_OFF, m_midiout);
    }

    ~CSurf_FP_8_SessionManager() = default;

    void Refresh(const bool force = false) const {
        SetButtonValues(force);
    }

    void SelectSession(const SessionTypes _session_type) {
        session_type = _session_type;
        SetButtonValues();
    }

    void HandleChannelButton(const int value) {
        if (value == 0) {
            return;
        }

        if (context->GetShiftRight()) {
            handleFunctionKey("9");
            return;
        }
        if (context->GetShiftLeft()) {
            handleFunctionKey("1");
            return;
        }
        session_type = Channel;
        SetButtonValues();
    }

    void HandleZoomButton(const int value) {
        if (value == 0) {
            return;
        }

        if (context->GetShiftRight()) {
            handleFunctionKey("10");
            return;
        }
        if (context->GetShiftLeft()) {
            handleFunctionKey("2");
            return;
        }
        session_type = Zoom;
        SetButtonValues();
    }

    void HandleScrollButton(const int value) {
        if (value == 0) {
            return;
        }

        if (context->GetShiftRight()) {
            handleFunctionKey("11");
            return;
        }
        if (context->GetShiftLeft()) {
            handleFunctionKey("3");
            return;
        }
        session_type = Scroll;
        SetButtonValues();
    }

    void HandleBankButton(const int value) {
        if (value == 0) {
            return;
        }

        if (context->GetShiftRight()) {
            handleFunctionKey("12");
            return;
        }
        if (context->GetShiftLeft()) {
            handleFunctionKey("4");
            return;
        }
        session_type = Bank;
        SetButtonValues();
    }

    void HandleMasterButton(const int value) {
        if (value == 0) {
            return;
        }

        if (context->GetShiftRight()) {
            handleFunctionKey("13");
            return;
        }
        if (context->GetShiftLeft()) {
            handleFunctionKey("5");
            return;
        }

        if (settings->GetMasterFaderModeEnabled()) {
            context->ToggleMasterFaderMode();
        } else {
            session_type = Master;
        }

        SetButtonValues();
    }

    void HandleClickButton(const int value) {
        if (value == 0) {
            return;
        }

        if (context->GetShiftRight()) {
            handleFunctionKey("14");
            return;
        }
        if (context->GetShiftLeft()) {
            handleFunctionKey("6");
            return;
        }
        session_type = Click;
        SetButtonValues();
    }

    void HandleSectionButton(const int value) {
        if (value == 0) {
            return;
        }

        if (context->GetShiftRight()) {
            handleFunctionKey("15");
            return;
        }
        if (context->GetShiftLeft()) {
            handleFunctionKey("7");
            return;
        }
        // Once selected and repressing it again, it will create a region from the time selection
        if (session_type == Section) {
            Main_OnCommandAsyncEx(40306, 0, nullptr); // Markers: Insert region from time selection and edit...
        }
        session_type = Section;
        SetButtonValues();
    }

    void HandleMarkerButton(const int value) {
        if (value == 0) {
            return;
        }

        if (context->GetShiftRight()) {
            handleFunctionKey("16");
            return;
        }
        if (context->GetShiftLeft()) {
            handleFunctionKey("8");
            return;
        }
        session_type = Marker;
        SetButtonValues();
    }

    void HandlePrevButton(const int value) const {
        if (value == 0) {
            prevButton->SetValue(BTN_VALUE_OFF);
            return;
        }

        prevButton->SetValue(BTN_VALUE_ON);

        if (context->GetTransportSeekSpeed() > 0) {
            context->DecrementTransportSeekSpeed();
            return;
        }

        switch (session_type) {
            case Channel:
                trackNavigator->DecrementOffset(context->GetShiftLeft() ? context->GetNbBankChannels() : 1);
                TrackList_UpdateAllExternalSurfaces();
                break;
            case Zoom:
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40112, 0, nullptr) // View: Zoom out vertical
                    : Main_OnCommandAsyncEx(1011, 0, nullptr); // View: Zoom out horizontal
                break;
            case Scroll:
                // TODO: Change to up/down, left/right scrolling
                Main_OnCommandAsyncEx(40286, 0, nullptr); // Track: Go to previous track
                break;
            case Bank:
                trackNavigator->DecrementOffset(context->GetShiftLeft() ? 1 : context->GetNbBankChannels());
                TrackList_UpdateAllExternalSurfaces();
                break;
            case Master:
                trackNavigator->DecrementOffset(context->GetShiftLeft() ? context->GetNbBankChannels() : 1);
                TrackList_UpdateAllExternalSurfaces();
                break;
            case Click:
                Main_OnCommandAsyncEx(42456, 0, nullptr); // Options: Set metronome speed to 1x
                break;
            case Section:
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40625, 0, nullptr)                // Time selection: Set start point
                    : Main_OnCommandStringEx("_SWS_SELPREVMORR", 0, nullptr); // SWS: Goto/select previous marker/region
                break;
            case Marker:
                Main_OnCommandStringEx("_SWS_SELPREVMORR", 0, nullptr); // SWS: Goto/select previous marker/region
                break;
        }
    }

    void HandleNextButton(const int value) const {
        if (value == 0) {
            nextButton->SetValue(BTN_VALUE_OFF);
            return;
        }

        nextButton->SetValue(BTN_VALUE_ON);

        if (context->GetTransportSeekSpeed() > 0) {
            context->IncrementTransportSeekSpeed();
            return;
        }

        switch (session_type) {
            case Channel:
                trackNavigator->IncrementOffset(context->GetShiftLeft() ? context->GetNbBankChannels() : 1);
                TrackList_UpdateAllExternalSurfaces();
                break;
            case Zoom:
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40111, 0, nullptr) // View: Zoom in vertical
                    : Main_OnCommandAsyncEx(1012, 0, nullptr); // View: Zoom in horizontal
                break;
            case Scroll:
                Main_OnCommandAsyncEx(40285, 0, nullptr); // Track: Go to next track
                break;
            case Bank:
                trackNavigator->IncrementOffset(context->GetShiftLeft() ? 1 : context->GetNbBankChannels());
                TrackList_UpdateAllExternalSurfaces();
                break;
            case Master:
                trackNavigator->IncrementOffset(context->GetShiftLeft() ? context->GetNbBankChannels() : 1);
                TrackList_UpdateAllExternalSurfaces();
                break;
            case Click:
                Main_OnCommandAsyncEx(42457, 0, nullptr); // Options: Set metronome speed to 2x
                break;
            case Section:
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40626, 0, nullptr)                // Time selection: Set end point
                    : Main_OnCommandStringEx("_SWS_SELNEXTMORR", 0, nullptr); // SWS: Goto/select next marker/region
                break;
            case Marker:
                Main_OnCommandStringEx("_SWS_SELNEXTMORR", 0, nullptr); // SWS: Goto/select next marker/region
                break;
        }
    }

    void HandleEncoderIncrement(const int value) const {
        if (context->GetTransportSeekSpeed() > 0) {
            context->IncrementTransportSeekSpeed();
            return;
        }

        switch (session_type) {
            case Channel: {
                if (context->IsVcaSpillMultiMode() && context->GetShiftLeft()) {
                    trackNavigator->IncrementVcaSpillModeOffset(1);
                }
                trackNavigator->IncrementOffset(context->GetShiftLeft() ? context->GetNbBankChannels() : 1);
                break;
            }

            case Zoom: {
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40111, 0, nullptr) // View: Zoom in vertical
                    : Main_OnCommandAsyncEx(1012, 0, nullptr); // View: Zoom in horizontal
                break;
            }

            case Scroll: {
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40141, 0, nullptr)  // View: Scroll view left
                    : Main_OnCommandAsyncEx(40139, 0, nullptr); // View: Scroll view up
                break;
            }

            case Bank: {
                trackNavigator->IncrementOffset(context->GetShiftLeft() ? 1 : context->GetNbBankChannels());
                break;
            }

            case Master: {
                context->GetShiftLeft()
                    ? IncrementMasterPan(value, true)
                    : context->GetShiftRight()
                          ? IncrementMasterPan(value, false)
                          : Main_OnCommandStringEx("_XENAKIOS_NUDMASVOL1DBU", 0, nullptr);
                // Xenakios/SWS: Nudge master volume 1 dB up;
                break;
            }

            case Click: {
                IncrementMetronomeVolume();
                break;
            }

            case Section: {
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40105, 0, nullptr) // View: Move cursor right one pixel
                    : context->GetShiftRight()
                          ? Main_OnCommandAsyncEx(40103, 0, nullptr)
                          // Time selection: Move cursor right, creating time selection
                          : Main_OnCommandAsyncEx(41044, 0, nullptr); // Move edit cursor forward one beat
                break;
            }

            case Marker: {
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40105, 0, nullptr)  // View: Move cursor right one pixel
                    : Main_OnCommandAsyncEx(41044, 0, nullptr); // Move edit cursor forward one beat
                break;
            }
        }
    }

    void HandleEncoderDecrement(const int value) const {
        if (context->GetTransportSeekSpeed() > 0) {
            context->DecrementTransportSeekSpeed();
            return;
        }

        switch (session_type) {
            case Channel: {
                if (context->IsVcaSpillMultiMode() && context->GetShiftLeft()) {
                    trackNavigator->DecrementVcaSpillModeOffset(1);
                }
                trackNavigator->DecrementOffset(context->GetShiftLeft() ? context->GetNbBankChannels() : 1);
                break;
            }

            case Zoom: {
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40112, 0, nullptr) // View: Zoom out vertical
                    : Main_OnCommandAsyncEx(1011, 0, nullptr); // View: Zoom out horizontal
                break;
            }

            case Scroll: {
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40140, 0, nullptr)  // View: Scroll view right
                    : Main_OnCommandAsyncEx(40138, 0, nullptr); // View: Scroll view down
                break;
            }

            case Bank: {
                trackNavigator->DecrementOffset(context->GetShiftLeft() ? 1 : context->GetNbBankChannels());
                break;
            }

            case Master: {
                context->GetShiftLeft()
                    ? DecrementMasterPan(value, true)
                    : context->GetShiftRight()
                          ? DecrementMasterPan(value, false)
                          : Main_OnCommandStringEx("_XENAKIOS_NUDMASVOL1DBD", 0, nullptr);
                // Xenakios/SWS: Nudge master volume 1 dB down
                break;
            }

            case Click: {
                DecrementMetronomeVolume();
                break;
            }

            case Section: {
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40104, 0, nullptr)
                    // View: Move cursor left one pixel, View: Move cursor right one pixel
                    : context->GetShiftRight()
                          ? Main_OnCommandAsyncEx(40102, 0, nullptr)
                          // Time selection: Move cursor left, creating time selection, Time selection: Move cursor left, creating time selection
                          : Main_OnCommandAsyncEx(41045, 0, nullptr);
                // Move edit cursor back one beat, Move edit cursor forward one beat
                break;
            }

            case Marker: {
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40104, 0, nullptr)
                    // View: Move cursor left one pixel, View: Move cursor right one pixel
                    : Main_OnCommandAsyncEx(41045, 0, nullptr);
                // Move edit cursor back one beat, Move edit cursor forward one beat
                break;
            }
        }
    }

    void HandleEncoderClick(const int value) const {
        if (context->GetTransportSeekSpeed() > 0 || value == 0) {
            return;
        }

        switch (session_type) {
            case Channel:
                break;
            case Zoom:
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40113, 0, nullptr)  // View: Toggle track zoom to maximum height
                    : Main_OnCommandAsyncEx(40110, 0, nullptr); // View: Toggle track zoom to minimum height
                break;
            case Scroll:
                context->GetShiftLeft()
                    ? Main_OnCommandStringEx("_SWS_HSCROLLPLAY50", 0, nullptr)
                    // SWS: Horizontal scroll to put play cursor at 50%
                    : Main_OnCommandAsyncEx(40913, 0, nullptr); // Track: Vertical scroll selected tracks into view
                break;
            case Bank:
                break;
            case Master:
                context->GetShiftLeft()
                    ? SetMasterPanToCenter()
                    : Main_OnCommandStringEx("_XENAKIOS_SETMASTVOLTO0", 0, nullptr);
                // Xenakios/SWS: Set master volume to 0 dB
                break;
            case Click:
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40363, 0, nullptr)  // Options: Show metronome/pre-roll settings
                    : Main_OnCommandAsyncEx(40364, 0, nullptr); // Options: Toggle metronome
                break;
            case Section:
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(41041, 0, nullptr) // Move edit cursor to start of current measure
                    : context->GetShiftRight()
                          ? Main_OnCommandAsyncEx(40306, 0, nullptr)
                          // Markers: Insert region from time selection and edit...
                          : Main_OnCommandAsyncEx(40616, 0, nullptr); // Markers: Edit region near cursor
                break;
            case Marker:
                context->GetShiftLeft()
                    ? Main_OnCommandAsyncEx(40171, 0, nullptr) // Markers: Insert and/or edit marker at current position
                    : context->GetShiftRight()
                          ? Main_OnCommandAsyncEx(40613, 0, nullptr)  // Markers: Delete marker near cursor
                          : Main_OnCommandAsyncEx(40157, 0, nullptr); // Markers: Insert marker at current position

                break;
        }
    }

    void HandleSessionNavEncoderChange(const int value) const {
        if (hasBit(value, 6)) {
            HandleEncoderDecrement(value - 64);
        } else {
            HandleEncoderIncrement(value);
        }
    }
};

#endif
