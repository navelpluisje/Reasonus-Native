#ifndef CSURF_FP_8_PAN_MANAGER_C_
#define CSURF_FP_8_PAN_MANAGER_C_

#include "csurf_fp_8_channel_manager.hpp"

class CSurf_FP_8_PanManager : public CSurf_FP_8_ChannelManager {
    DWORD mute_start[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    DWORD solo_start[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
    DWORD touch_start[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

protected:
    bool has_last_touched_fx_enabled = false;

    void GetFaderValue(
        MediaTrack *media_track,
        int *fader_value,
        int *value_bar_value,
        std::string *_pan1,
        std::string *_pan2
    ) const {
        // get the corrcet values
        int pan_mode = 0;
        double volume = 0.0;
        double pan1 = 0.0;
        double pan2 = 0.0;

        GetTrackUIVolPan(media_track, &volume, &pan1);
        GetTrackUIPan(media_track, &pan1, &pan2, &pan_mode);
        *_pan1 = GetPan1String(pan1, pan_mode);
        *_pan2 = GetPan2String(pan2, pan_mode);
        *value_bar_value = static_cast<int>(volToNormalized(volume) * 127);

        if (context->IsChannelMode(PanMode1)) {
            *fader_value = static_cast<int>(panToNormalized(pan1) * 16383.0);
        } else if (context->IsChannelMode(PanMode2)) {
            *fader_value = static_cast<int>(panToNormalized(pan2) * 16383.0);
        }
    }

private:
    std::string GetChunkName(const int pan_mode) const {
        if (context->IsChannelMode(PanMode1)) {
            return pan_mode == PAN_MODE_DUAL_PAN ? "<DUALPANENVL2" : "<PANENV2";
        }
        if (context->IsChannelMode(PanMode2) && pan_mode > PAN_MODE_BALANCE_PAN) {
            return pan_mode == PAN_MODE_DUAL_PAN ? "<DUALPANENV2" : "<WIDTHENV2";
        }
        return "";
    }

public:
    CSurf_FP_8_PanManager(
        const std::vector<CSurf_FP_8_Track *> &tracks,
        CSurf_FP_8_Navigator *navigator,
        CSurf_Context *context,
        midi_Output *m_midiout) : CSurf_FP_8_ChannelManager(tracks, navigator, context, m_midiout) {
        CSurf_FP_8_PanManager::UpdateTracks(true);
    }

    ~CSurf_FP_8_PanManager() override = default;

    void UpdateTracks(const bool force_update) override {
        const WDL_PtrList<MediaTrack> media_tracks = navigator->GetBankTracks();
        const std::vector<std::string> time_code;

        for (int i = 0; i < context->GetNbChannels(); i++) {
            MediaTrack *media_track;
            bool is_master_track = false;
            int fader_value = 0;
            int value_bar_value = 0;
            std::string str_pan_1;
            std::string str_pan_2;

            const CSurf_FP_8_Track *faderport_channel = tracks.at(i);

            if (context->GetMasterFaderMode() && i == context->GetNbChannels() - 1) {
                media_track = GetMasterTrack(nullptr);
                is_master_track = true;
            } else {
                media_track = media_tracks.Get(i);
            }

            if (media_track == nullptr || (CountTracks(nullptr) < i && !is_master_track)) {
                faderport_channel->ClearTrack(true, force_update);
                continue;
            }

            const bool track_selected = DAW::IsTrackSelected(media_track);
            const bool is_armed = DAW::IsTrackArmed(media_track);

            GetFaderValue(media_track, &fader_value, &value_bar_value, &str_pan_1, &str_pan_2);
            const bool is_selected = (context->GetArm() && is_armed) || (!context->GetArm() && track_selected);

            SetTrackColors(media_track, is_selected, true);
            faderport_channel->SetTrackColor(color, force_update);

            faderport_channel->SetSelectButtonValue(
                !context->GetArm() && is_armed && !settings->GetDistractionFreeMode()
                    ? BTN_VALUE_BLINK
                    : BTN_VALUE_ON,
                force_update);
            faderport_channel->SetMuteButtonValue(
                DAW::IsTrackMuted(media_track) ? BTN_VALUE_ON : BTN_VALUE_OFF,
                force_update
            );
            faderport_channel->SetSoloButtonValue(
                DAW::IsTrackSoloed(media_track) ? BTN_VALUE_ON : BTN_VALUE_OFF,
                force_update
            );

            faderport_channel->SetFaderValue(fader_value, force_update);
            faderport_channel->SetValueBarMode(VALUEBAR_MODE_FILL);
            faderport_channel->SetValueBarValue(value_bar_value);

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
                str_pan_1.c_str(),
                context->IsChannelMode(PanMode1) ? INVERT : NON_INVERT,
                force_update
            );
            faderport_channel->SetDisplayLine(
                DISPLAY_LINE_4,
                ALIGN_CENTER,
                str_pan_2.c_str(),
                context->IsChannelMode(PanMode2) ? INVERT : NON_INVERT,
                force_update
            );
        }
    }

    void HandleSelectClick(const int index, const int value) override {
        if (value == 0) {
            return;
        }
        MediaTrack *media_track = navigator->GetTrackByIndex(index);

        if (context->GetArm()) {
            DAW::ToggleTrackArmed(media_track);
            return;
        }

        if (context->GetShiftChannelRight()) {
            DAW::SetSelectedTracksRange(media_track);
            return;
        }

        if (context->GetShiftChannelLeft()) {
            DAW::ToggleTrackSelected(media_track);
            return;
        }

        DAW::SetUniqueSelectedTrack(media_track);
    }

    void HandleMuteClick(const int index, const int value) override {
        const DWORD now = GetTickCount();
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
        const DWORD now = GetTickCount();
        MediaTrack *media_track = navigator->GetTrackByIndex(index);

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
        const int pan_mode = DAW::GetTrackPanMode(media_track);

        if (context->GetShiftChannelLeft() && settings->GetFaderReset()) {
            if (context->IsChannelMode(PanMode1)) {
                DAW::SetTrackPan1(media_track, pan_mode < 6 ? 0.0 : 1.0);
            } else if (context->IsChannelMode(PanMode2)) {
                DAW::SetTrackPan2(media_track, pan_mode < 5 ? 0.0 : 1.0);
            }
            return;
        }

        if (
            GetTrackAutomationMode(media_track) == AUTOMATION_TOUCH
            || GetTrackAutomationMode(media_track) == AUTOMATION_LATCH
            || GetTrackAutomationMode(media_track) == AUTOMATION_PREVIEW
        ) {
            touch_start[index] = value > 0 ? 1 : 0;
            if (touch_start[index] > 0) {
                if (context->IsChannelMode(PanMode1)) {
                    DAW::SetTrackPan1(media_track, DAW::GetTrackPan1(media_track));
                } else if (context->IsChannelMode(PanMode2)) {
                    DAW::SetTrackPan2(media_track, DAW::GetTrackPan2(media_track));
                }
            }
        }

        /**
         * Check if we have the proper conditions to continue with Single point automation
         * All pan related values (except for width) are displayed reversed.
         * Therefore some fo the values are inverted as well, to make it mork as it should
         */
        if (HasSinglePointAutomation(media_track, index, value)) {
            const std::string chunk_name = GetChunkName(pan_mode);
            double pan1 = 0.0;
            double pan2 = 0.0;
            int dummy = 0;

            // Get the value to write for the automation
            if (value > 0) {
                // We need to set it to read first to get the actual volume of the envelope
                SetTrackAutomationMode(media_track, AUTOMATION_READ);
                GetTrackUIPan(media_track, &pan1, &pan2, &dummy);
                SetTrackAutomationMode(media_track, AUTOMATION_TRIM);
            } else {
                GetTrackUIPan(media_track, &pan1, &pan2, &dummy);
            }

            if (context->IsChannelMode(PanMode2) && pan_mode == PAN_MODE_DUAL_PAN) {
                pan2 = 0 - pan2;
            }

            HandleSinglePointAutomation(
                media_track,
                index,
                value,
                chunk_name,
                context->IsChannelMode(PanMode1) ? 0 - pan1 : pan2,
                SPA_Track
            );
        }
    }

    void HandleFaderMove(const int index, const int msb, const int lsb) override {
        MediaTrack *media_track = navigator->GetTrackByIndex(index);

        if (context->IsChannelMode(PanMode1)) {
            DAW::SetTrackPan1(media_track, normalizedToPan(int14ToNormalized(msb, lsb)));
        } else if (context->IsChannelMode(PanMode2)) {
            DAW::SetTrackPan2(media_track, normalizedToPan(int14ToNormalized(msb, lsb)));
        }
    }
};

#endif
