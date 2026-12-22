#ifndef CSURF_FP_8_TRACK_MANAGER_C_
#define CSURF_FP_8_TRACK_MANAGER_C_

#include <array>
#include <regex>
#include <WDL/db2val.h>
#include "csurf_fp_8_channel_manager.hpp"

class CSurf_FP_8_TrackManager : public CSurf_FP_8_ChannelManager {
    int mute_start[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    int solo_start[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    int touch_start[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    DoubleClickState dbc_state[16] = {
        DoubleClickState(), DoubleClickState(), DoubleClickState(), DoubleClickState(), DoubleClickState(),
        DoubleClickState(), DoubleClickState(), DoubleClickState(), DoubleClickState(), DoubleClickState(),
        DoubleClickState(), DoubleClickState(), DoubleClickState(), DoubleClickState(), DoubleClickState(),
        DoubleClickState()
    };

    bool has_last_touched_fx_enabled = false;
    bool has_touch_mode = false;

protected:
    void GetFaderValue(
        MediaTrack *media_track,
        int *fader_value,
        int *value_bar_value,
        std::string *pan1_value,
        std::string *pan2_value
    ) const {
        int pan_mode = 0;
        double volume = 0.0;
        double pan1 = 0.0;
        double pan2 = 0.0;

        GetTrackUIVolPan(media_track, &volume, &pan1);
        GetTrackUIPan(media_track, &pan1, &pan2, &pan_mode);
        if (pan_mode < PAN_MODE_STEREO_PAN) {
            pan_mode = PAN_MODE_BALANCE_PAN;
        }

        *pan1_value = GetPan1String(pan1, pan_mode);
        if (pan_mode != PAN_MODE_BALANCE_PAN) {
            *pan2_value = GetPan2String(pan2, pan_mode);
        } else {
            *pan2_value = *pan1_value;
        }

        // get the valuebar value to determine the value to display
        double valuebar_value;
        switch (stoi(context->GetSetting("displays", "track-value-bar-value"))) {
            case VALUEBAR_VALUE_VOLUME:
                valuebar_value = volToNormalized(volume);
                break;
            case VALUEBAR_VALUE_PAN_1:
                valuebar_value = panToNormalized(pan1);
                break;
            case VALUEBAR_VALUE_PAN_2:
                valuebar_value = panToNormalized(pan2);
                break;
            default:
                valuebar_value = volToNormalized(volume);
        }

        *fader_value = static_cast<int>(volToNormalized(volume) * 16383.0);
        *value_bar_value = static_cast<int>(valuebar_value * 127);
    }

    static std::string GetDisplayLineValue(MediaTrack *media_track, const DisplayValue display_value) {
        double pan1 = 0.0;
        double pan2 = 0.0;
        int pan_mode;

        switch (display_value) {
            case DISPLAY_VALUE_NAME:
                return DAW::GetTrackName(media_track);

            case DISPLAY_VALUE_VOLUME:
                return GetVolumeString(DAW::GetTrackVolume(media_track));

            case DISPLAY_VALUE_PAN_1:
                GetTrackUIPan(media_track, &pan1, &pan2, &pan_mode);
                return GetPan1String(pan1, pan_mode);

            case DISPLAY_VALUE_PAN_2:
                GetTrackUIPan(media_track, &pan1, &pan2, &pan_mode);
                return GetPan2String(pan2, pan_mode);

            case DISPLAY_VALUE_TRACK_NB:
                return DAW::GetTrackIndex(media_track);

            case DISPLAY_VALUE_PHASE:
                return GetPhaseString(DAW::GetTrackPhase(media_track));

            case DISPLAY_VALUE_ARMED:
                return GetArmedString(DAW::IsTrackArmed(media_track));

            case DISPLAY_VALUE_AUTOMATION:
                return GetAutomationString(DAW::GetTrackAutomationMode(media_track));

            case DISPLAY_VALUE_FX_STATE:
                return GetTrackFXString(!DAW::GetTrackFxBypassed(media_track));

            default:
                return "";
        }
    }

    void SetMasterTrackDisplay(
        MediaTrack *media_track,
        const CSurf_FP_8_Track *faderport_channel,
        const bool force_update
    ) const {
        double pan1 = 0.0;
        double pan2 = 0.0;
        int pan_mode;
        GetTrackUIPan(media_track, &pan1, &pan2, &pan_mode);

        faderport_channel->SetDisplayMode(DISPLAY_MODE_2, force_update);
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_1,
            ALIGN_CENTER,
            DAW::GetTrackName(media_track).c_str(),
            NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_2,
            ALIGN_CENTER,
            GetVolumeString(DAW::GetTrackVolume(media_track)).c_str(),
            NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_3,
            ALIGN_CENTER,
            GetPan1String(pan1, pan_mode).c_str(),
            NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_4,
            ALIGN_CENTER,
            GetPan2String(pan2, pan_mode).c_str(),
            NON_INVERT,
            force_update
        );
    }

    void SetVcaLeadTrackDisplay(
        MediaTrack *media_track,
        const CSurf_FP_8_Track *faderport_channel,
        const bool force_update
    ) const {
        const MediaTrack *vca_lead_track = navigator->GetVcaSpillModeLeadTrack();
        faderport_channel->SetDisplayMode(DISPLAY_MODE_2, force_update);
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_1,
            ALIGN_CENTER,
            DAW::GetTrackName(media_track).c_str(),
            NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_2,
            ALIGN_CENTER,
            DAW::GetTrackIndex(media_track).c_str(),
            NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_3,
            ALIGN_CENTER,
            "",
            NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_4,
            ALIGN_CENTER,
            "VCA Lead",
            vca_lead_track == media_track ? INVERT : NON_INVERT,
            force_update
        );
    }

    void SetArmedModeTrackDisplay(
        MediaTrack *media_track,
        const CSurf_FP_8_Track *faderport_channel,
        const bool force_update
    ) const {
        faderport_channel->SetDisplayMode(DISPLAY_MODE_2, force_update);
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_1,
            ALIGN_CENTER,
            DAW::GetTrackName(media_track).c_str(),
            NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_2,
            ALIGN_CENTER,
            DAW::GetTrackInputName(media_track).c_str(),
            NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_3,
            ALIGN_CENTER,
            DAW::GetTrackMonitorMode(media_track).c_str(),
            NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_4,
            ALIGN_CENTER,
            DAW::GetTrackRecordingMode(media_track).c_str(),
            NON_INVERT,
            force_update
        );
    }

    void SetTimeCodeTrackDisplay(
        MediaTrack *media_track,
        const CSurf_FP_8_Track *faderport_channel,
        const std::string &time_code_value,
        const bool force_update
    ) const {
        faderport_channel->SetDisplayMode(DISPLAY_MODE_0, force_update);
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_1,
            ALIGN_LEFT,
            DAW::GetTrackName(media_track).c_str(),
            NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_2,
            ALIGN_CENTER,
            DAW::GetTrackIndex(media_track).c_str(),
            NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_3, ALIGN_CENTER,
            time_code_value.c_str(),
            INVERT,
            force_update
        );
    }

    void SetRegularTrackDisplay(
        MediaTrack *media_track,
        const CSurf_FP_8_Track *faderport_channel,
        const bool force_update
    ) const {
        const std::array<int, 4> display_line_values = context->GetDisplayLineValues();
        const std::array<int, 4> display_align_values = context->GetDisplayAlignValues();
        const std::array<int, 4> display_invert_values = context->GetDisplayInvertValues();

        // Just the reular track layout.
        // Get display mode and display line options.
        faderport_channel->SetDisplayMode(
            static_cast<DisplayMode>(settings->GetTrackDisplay()),
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_1,
            static_cast<Alignment>(display_align_values[DISPLAY_LINE_1]),
            GetDisplayLineValue(
                media_track,
                static_cast<DisplayValue>(display_line_values[DISPLAY_LINE_1])
            ).c_str(),
            display_invert_values[DISPLAY_LINE_1] > 0 ? INVERT : NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_2,
            static_cast<Alignment>(display_align_values[DISPLAY_LINE_2]),
            GetDisplayLineValue(
                media_track,
                static_cast<DisplayValue>(display_line_values[DISPLAY_LINE_2])
            ).c_str(),
            display_invert_values[DISPLAY_LINE_2] > 0 ? INVERT : NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_3,
            static_cast<Alignment>(display_align_values[DISPLAY_LINE_3]),
            GetDisplayLineValue(
                media_track,
                static_cast<DisplayValue>(display_line_values[DISPLAY_LINE_3])
            ).c_str(),
            display_invert_values[DISPLAY_LINE_3] > 0 ? INVERT : NON_INVERT,
            force_update
        );
        faderport_channel->SetDisplayLine(
            DISPLAY_LINE_4,
            static_cast<Alignment>(display_align_values[DISPLAY_LINE_4]),
            GetDisplayLineValue(
                media_track,
                static_cast<DisplayValue>(display_line_values[DISPLAY_LINE_4])
            ).c_str(),
            display_invert_values[DISPLAY_LINE_4] > 0 ? INVERT : NON_INVERT,
            force_update
        );
    }

public:
    CSurf_FP_8_TrackManager(
        const std::vector<CSurf_FP_8_Track *> &tracks,
        CSurf_FP_8_Navigator *navigator,
        CSurf_Context *context,
        midi_Output *m_midiout
    ) : CSurf_FP_8_ChannelManager(tracks, navigator, context, m_midiout) {
        CSurf_FP_8_TrackManager::UpdateTracks(true);
    }

    ~CSurf_FP_8_TrackManager() override = default;

    void UpdateTracks(bool force_update) override {
        const WDL_PtrList<MediaTrack> media_tracks = navigator->GetBankTracks();
        WDL_PtrList<MediaTrack> vca_lead_tracks;
        std::vector<std::string> time_code;
        const auto valuebar_mode = static_cast<ValuebarMode>(
            stoi(context->GetSetting("displays", "track-value-bar-mode"))
        );
        const std::array<int, 4> display_line_values = context->GetDisplayLineValues();
        const std::array<int, 4> display_align_values = context->GetDisplayAlignValues();
        const std::array<int, 4> display_invert_values = context->GetDisplayInvertValues();

        if (has_last_touched_fx_enabled != context->GetLastTouchedFxMode()) {
            force_update = true;
        }

        if (context->GetShowTimeCode()) {
            time_code = DAW::GetProjectTime(settings->GetOverwriteTimeCode(), settings->GetSurfaceTimeCode());
        }

        if (context->IsVcaSpillMultiMode()) {
            vca_lead_tracks = navigator->GetVcaLeadBankTracks();
        }

        for (int i = 0; i < context->GetNbChannels(); i++) {
            MediaTrack *media_track;
            bool is_master_track = false;
            bool is_vca_spill_mode = false;
            int fader_value = 0;
            int valuebar_value = 0;
            std::string strPan1;
            std::string strPan2;

            CSurf_FP_8_Track *faderport_channel = tracks.at(i);

            if (context->GetMasterFaderMode() && i == context->GetNbChannels() - 1) {
                media_track = GetMasterTrack(nullptr);
                is_master_track = true;
            } else if (
                !context->IsVcaSpillMultiMode()
                && context->HasSelectedVcaSpillModeTrack()
                && i == context->GetNbChannels() - 1
            ) {
                media_track = navigator->GetVcaSpillModeLeadTrack();
                is_vca_spill_mode = true;
            } else if (
                context->IsVcaSpillMultiMode()
                && i >= context->GetNbChannels() - settings->GetVcaSpillModeMultiLeadCount()
            ) {
                media_track = vca_lead_tracks.Get(
                    i - (context->GetNbChannels() - settings->GetVcaSpillModeMultiLeadCount())
                );
                is_vca_spill_mode = true;
            } else {
                media_track = media_tracks.Get(i);
            }

            if (media_track == nullptr || (CountTracks(nullptr) < i && !is_master_track && !is_vca_spill_mode)) {
                const int index = context->GetNbChannels() - (static_cast<int>(time_code.size()) + i);

                if (index < 1) {
                    faderport_channel->ClearTrack(false, force_update);
                    faderport_channel->SetDisplayMode(DISPLAY_MODE_0, force_update);
                    faderport_channel->SetDisplayLine(0, ALIGN_LEFT, "", NON_INVERT, force_update);
                    faderport_channel->SetDisplayLine(1, ALIGN_CENTER, "", NON_INVERT, force_update);
                    faderport_channel->SetDisplayLine(2, ALIGN_CENTER, time_code.at(abs(index)).c_str(), INVERT,
                                                      force_update);
                } else {
                    faderport_channel->ClearTrack(true, force_update);
                }
                continue;
            }

            const bool track_selected = DAW::IsTrackSelected(media_track);
            const bool is_armed = DAW::IsTrackArmed(media_track);

            GetFaderValue(media_track, &fader_value, &valuebar_value, &strPan1, &strPan2);
            const bool is_selected = (context->GetArm() && is_armed) || (!context->GetArm() && track_selected);

            SetTrackColors(media_track, is_selected, true);
            faderport_channel->SetTrackColor(color, force_update);
            // If the track is armed always blink as an indication it is armed
            faderport_channel->SetSelectButtonValue(
                !context->GetArm() && is_armed && !settings->GetDistractionFreeMode()
                    ? BTN_VALUE_BLINK
                    : BTN_VALUE_ON,
                force_update
            );
            faderport_channel->SetMuteButtonValue(DAW::IsTrackMuted(media_track) ? BTN_VALUE_ON : BTN_VALUE_OFF,
                                                  force_update);
            faderport_channel->SetSoloButtonValue(DAW::IsTrackSoloed(media_track) ? BTN_VALUE_ON : BTN_VALUE_OFF,
                                                  force_update);

            faderport_channel->SetFaderValue(fader_value, force_update || has_touch_mode);

            // Get value bar type and value type
            faderport_channel->SetValueBarMode(context->GetArm() ? VALUEBAR_MODE_FILL : valuebar_mode);
            faderport_channel->SetValueBarValue(valuebar_value);

            if (is_master_track) {
                SetMasterTrackDisplay(media_track, faderport_channel, force_update);
            } else if (is_vca_spill_mode) {
                SetVcaLeadTrackDisplay(media_track, faderport_channel, force_update);
            } else if (context->GetArm() && is_armed) {
                SetArmedModeTrackDisplay(media_track, faderport_channel, force_update);
            } else {
                faderport_channel->SetVuMeterValue(DAW::GetTrackSurfacePeakInfo(media_track), true);
                const int index = context->GetNbBankChannels() - (static_cast<int>(time_code.size()) + i);

                // If the index is below 1, we have a timcode display
                if (index < 1) {
                    SetTimeCodeTrackDisplay(media_track, faderport_channel, time_code.at(abs(index)), force_update);
                } else {
                    SetRegularTrackDisplay(media_track, faderport_channel, force_update);
                }
            }
        }

        has_last_touched_fx_enabled = context->GetLastTouchedFxMode();
    }

    void HandleSelectClick(const int index, const int value) override {
        dbc_state[index].SetValue(value > 0);
        if (value == 0) {
            return;
        }

        const MediaTrack *vca_spill_media_track = navigator->GetVcaSpillModeLeadTrack();
        MediaTrack *media_track = navigator->GetTrackByIndex(index);

        const bool is_vca_spill_mode_track = vca_spill_media_track == media_track;

        if (context->GetArm() && !is_vca_spill_mode_track) {
            if (DAW::IsTrackParent(media_track)) {
                return;
            }
            DAW::ToggleTrackArmed(media_track);
            return;
        }

        if (context->GetShiftChannelRight() && !is_vca_spill_mode_track) {
            DAW::SetSelectedTracksRange(media_track);
            return;
        }

        if (context->GetShiftChannelLeft() && !is_vca_spill_mode_track) {
            DAW::ToggleTrackSelected(media_track);
            return;
        }

        // We have double-clicked the select button.
        if (dbc_state[index].IsActive()) {
            // Check if we have vca spill mode enabled and if the current track is a VCA lead. If so, trigger it
            if (settings->VcaSpillModeEnabled() &&
                DAW::TrackIsVcaLead(media_track)) {
                context->SetVcaSpillModeTrackIndex(
                    stoi(DAW::GetTrackIndex(media_track)) - 1,
                    context->GetShiftChannelLeft()
                );
                navigator->HandleVcaSpillModeTracks();
            }
            return;
        }

        DAW::SetUniqueSelectedTrack(media_track);
    }

    void HandleMuteClick(const int index, const int value) override {
        const int now = GetTickCount();
        MediaTrack *media_track = navigator->GetTrackByIndex(index);

        if (value == 0 && settings->GetMuteSoloMomentary()) {
            if (now - mute_start[index] > CSurf_Context::MOMENTARY_TIMEOUT) {
                DAW::ToggleTrackMuted(media_track);
            }
            mute_start[index] = 0;
        } else if (value > 0) {
            mute_start[index] = now;
            DAW::ToggleTrackMuted(media_track);
        }
    }

    void HandleSoloClick(const int index, const int value) override {
        MediaTrack *media_track = navigator->GetTrackByIndex(index);

        if (context->GetShiftChannelLeft()) {
            if (value != 0) {
                DAW::SetTrackSoloUnique(media_track);
            }
            return;
        }

        const int now = GetTickCount();

        if (value == 0 && settings->GetMuteSoloMomentary()) {
            if (now - solo_start[index] > CSurf_Context::MOMENTARY_TIMEOUT) {
                DAW::ToggleTrackSoloed(media_track);
            }
            solo_start[index] = 0;
        } else if (value > 0) {
            solo_start[index] = now;
            DAW::ToggleTrackSoloed(media_track);
        }
    }

    void HandleFaderTouch(const int index, const int value) override {
        MediaTrack *media_track = navigator->GetTrackByIndex(index);

        if (context->GetShiftChannelLeft() && settings->GetFaderReset()) {
            DAW::SetTrackVolume(media_track, 1.0);
            return;
        }

        if (
            GetTrackAutomationMode(media_track) == AUTOMATION_TOUCH
            || GetTrackAutomationMode(media_track) == AUTOMATION_LATCH
            || GetTrackAutomationMode(media_track) == AUTOMATION_PREVIEW
        ) {
            touch_start[index] = value > 0 ? 1 : 0;
            if (touch_start[index] > 0) {
                DAW::SetTrackVolume(media_track, DAW::GetTrackVolume(media_track));
            }
        }

        /**
         * Check if we have the proper conditions to continue with Single point automation
         */
        if (HasSinglePointAutomation(media_track, index, value)) {
            // Get the value to write for the automation
            double volume;
            // The slider max value in the REAPER settings has effect on the value to get and write for the automation
            // That's why we need the decibel offset and use it to determine the actual value to write to the automation.
            const double fader_offset = 12 - DAW::GetSliderMaxVolume();

            if (value > 0) {
                // We need to set it to read first to get the actual volume of the envelope
                SetTrackAutomationMode(media_track, AUTOMATION_READ);
                volume = DB2SLIDER(VAL2DB(DAW::GetTrackVolume(media_track)) - fader_offset);
                SetTrackAutomationMode(media_track, AUTOMATION_TRIM);
            } else {
                volume = DB2SLIDER(VAL2DB(DAW::GetTrackVolume(media_track)) - fader_offset);
            }

            HandleSinglePointAutomation(media_track, index, value, "<VOLENV2", volume, SPA_Track);
        }
    }

    void HandleFaderMove(const int index, const int msb, const int lsb) override {
        MediaTrack *media_track = navigator->GetTrackByIndex(index);

        DAW::SetTrackVolume(media_track, int14ToVol(msb, lsb));
    }
};

#endif
