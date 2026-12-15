#ifndef CSURF_FP_8_SENDS_MANAGER_C_
#define CSURF_FP_8_SENDS_MANAGER_C_

#include <WDL/db2val.h>
#include "csurf_fp_8_channel_manager.hpp"

class CSurf_FP_8_SendsManager : public CSurf_FP_8_ChannelManager {
    int nb_sends = 0;
    int current_send = 0;

protected:
    void GetFaderValue(
        MediaTrack *media_track,
        const int send_index,
        int *fader_value,
        int *value_bar_value,
        int *_pan,
        std::string *pan_str,
        const bool is_hardware_out
    ) const {
        const double volume = GetTrackSendInfo_Value(
            media_track,
            is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
            send_index,
            "D_VOL"
        );
        const double pan = GetTrackSendInfo_Value(
            media_track,
            is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
            send_index,
            "D_PAN"
        );

        *pan_str = GetPan1String(pan);
        *_pan = static_cast<int>(pan);

        if (context->GetShiftChannelLeft()) {
            *fader_value = static_cast<int>(panToNormalized(pan) * 16383.0);
            *value_bar_value = static_cast<int>(volToNormalized(volume) * 127);
        } else {
            *fader_value = static_cast<int>(volToNormalized(volume) * 16383.0);
            *value_bar_value = static_cast<int>(panToNormalized(pan) * 127);
        }
    }

    int GetSendIndex(MediaTrack *media_track, const bool add_hardware, bool *is_hardware_out) const {
        const bool respect_slots = settings->SendsShouldRespectSlots();
        int max_track_items = 0;
        for (int item: nb_track_items) {
            max_track_items = std::max(max_track_items, item);
        }
        const int slot_index = context->GetChannelManagerItemIndex(SendMode, max_track_items);

        if (respect_slots) {
            return DAW::GetTrackSendIndexBySlotIndex(media_track, slot_index, add_hardware, is_hardware_out);
        }

        const int hardware_count = GetTrackNumSends(media_track, SEND_MODE_HARDWARE);

        if (slot_index < hardware_count) {
            *is_hardware_out = true;
            return slot_index;
        }

        *is_hardware_out = false;
        return slot_index - hardware_count;
    }

    std::string GetLine3Content(
        MediaTrack *media_track,
        const int send_index,
        const bool is_hardware_out
    ) const {
        const auto send_value = is_hardware_out
                                    ? static_cast<DisplaySendValue>(settings->GetSendDisplayValueHardware())
                                    : static_cast<DisplaySendValue>(settings->GetSendDisplayValueSend());

        switch (send_value) {
            case DISPLAY_SEND_VALUE_VOLUME:
                return GetVolumeString(GetTrackSendInfo_Value(
                    media_track,
                    is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
                    send_index,
                    "D_VOL"
                ));

            case DISPLAY_SEND_VALUE_PAN:
                return GetPan1String(GetTrackSendInfo_Value(
                    media_track,
                    is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
                    send_index,
                    "D_PAN"
                ));

            case DISPLAY_SEND_VALUE_MUTE:
                return DAW::GetTrackSendMute(media_track, send_index, is_hardware_out)
                           ? "Muted"
                           : "";

            case DISPLAY_SEND_VALUE_PHASE:
                return DAW::GetTrackSendPhase(media_track, send_index, is_hardware_out)
                           ? "Phase Rev"
                           : "";

            case DISPLAY_SEND_VALUE_MONO:
                return DAW::GetTrackSendMono(media_track, send_index, is_hardware_out)
                           ? "Mono"
                           : "Stereo";

            case DISPLAY_SEND_VALUE_SEND_MODE:
                return DAW::GetTrackSurfaceSendMode(media_track, send_index, is_hardware_out);

            case DISPLAY_SEND_VALUE_AUTO_MODE:
                return DAW::GetTrackSurfaceSendAutoMode(media_track, send_index, is_hardware_out);

            case DISPLAY_SEND_VALUE_FIXED:
                return is_hardware_out ? "Hw out" : "";

            default:
                return "";
        }
    }

    std::string GetLine4Content(
        const int slot_index,
        const int display_index
    ) const {
        const bool respect_slots = settings->SendsShouldRespectSlots();
        if (nb_track_items[display_index] == 0) {
            return "";
        }
        if (!respect_slots) {
            return Progress(slot_index + 1, nb_track_items[display_index]);
        }
        return Progress(slot_index + 1, nb_sends);
    }

public:
    CSurf_FP_8_SendsManager(
        const std::vector<CSurf_FP_8_Track *> &tracks,
        CSurf_FP_8_Navigator *navigator,
        CSurf_Context *context,
        midi_Output *m_midiout) : CSurf_FP_8_ChannelManager(tracks, navigator, context, m_midiout) {
        context->ResetChannelManagerItemIndex(SendMode);
        context->SetChannelManagerType(Hui);
        context->SetAddSendReceiveMode(-1);
        CSurf_FP_8_SendsManager::UpdateTracks(true);
    }

    ~CSurf_FP_8_SendsManager() override = default;

    void UpdateTracks(const bool force_update) override {
        nb_sends = 0;
        const WDL_PtrList<MediaTrack> media_tracks = navigator->GetBankTracks();
        const bool respect_slots = settings->SendsShouldRespectSlots();
        MediaTrack *add_send_track;

        for (int i = 0; i < context->GetNbChannels(); i++) {
            MediaTrack *media_track = media_tracks.Get(i);
            const int _nb_track_sends = DAW::GetTrackSendCount(media_track, respect_slots);

            nb_track_items[i] = _nb_track_sends;
            nb_sends = std::max(_nb_track_sends, nb_sends);
        }

        context->SetChannelManagerItemsCount(SendMode, nb_sends);
        current_send = context->GetChannelManagerItemIndex(SendMode);

        for (int i = 0; i < context->GetNbChannels(); i++) {
            bool is_hardware_out;
            const CSurf_FP_8_Track *faderport_channel = tracks.at(i);
            MediaTrack *media_track = media_tracks.Get(i);

            const int slot_index = context->GetChannelManagerItemIndex(
                SendMode,
                respect_slots ? nb_sends : nb_track_items[i] - 1
            );

            if (media_track == nullptr) {
                faderport_channel->ClearTrack(true, force_update);

                if (i >= context->GetNbChannels() - 2) {
                    faderport_channel->SetDisplayMode(DISPLAY_MODE_2, force_update);
                    faderport_channel->SetDisplayLine(
                        DISPLAY_LINE_4,
                        ALIGN_CENTER,
                        GetLine4Content(slot_index, i).c_str(),
                        NON_INVERT,
                        force_update
                    );
                }
                continue;
            }

            const int send_index = GetSendIndex(media_track, false, &is_hardware_out);
            const bool add_send_enabled = context->GetAddSendReceiveMode() == i;

            if (add_send_enabled) {
                add_send_track = GetTrack(nullptr, context->GetCurrentSelectedSendReceive());
            }

            int pan = 0;
            int fader_value = 0;
            int value_bar_value = 0;
            std::string pan_str;

            SetTrackColors(media_track, DAW::IsTrackSelected(media_track), false);

            GetFaderValue(media_track, send_index, &fader_value, &value_bar_value, &pan, &pan_str, is_hardware_out);

            // Handle the displays
            faderport_channel->SetDisplayMode(DISPLAY_MODE_2, force_update);
            faderport_channel->SetDisplayLine(
                DISPLAY_LINE_1,
                ALIGN_CENTER,
                DAW::GetTrackName(media_track).c_str(),
                NON_INVERT,
                force_update
            );

            if (add_send_enabled) {
                faderport_channel->SetDisplayLine(
                    DISPLAY_LINE_2,
                    ALIGN_LEFT,
                    ("Trk: " + DAW::GetTrackIndex(add_send_track)).c_str(),
                    INVERT,
                    force_update
                );
                faderport_channel->SetDisplayLine(
                    DISPLAY_LINE_3,
                    ALIGN_CENTER,
                    DAW::GetTrackName(add_send_track).c_str(),
                    INVERT,
                    force_update
                );
            } else if (DAW::TrackHasSendOrHardware(media_track, send_index, is_hardware_out)) {
                faderport_channel->SetDisplayLine(
                    DISPLAY_LINE_2,
                    ALIGN_LEFT,
                    DAW::GetTrackSendName(media_track, send_index, is_hardware_out).c_str(),
                    INVERT,
                    force_update
                );
                faderport_channel->SetDisplayLine(
                    DISPLAY_LINE_3,
                    ALIGN_CENTER,
                    GetLine3Content(media_track, send_index, is_hardware_out).c_str(),
                    NON_INVERT,
                    force_update
                );
            } else {
                faderport_channel->SetDisplayLine(DISPLAY_LINE_2, ALIGN_LEFT, "", NON_INVERT, force_update);
                faderport_channel->SetDisplayLine(DISPLAY_LINE_3, ALIGN_CENTER, "", NON_INVERT, force_update);
            }

            faderport_channel->SetDisplayLine(
                DISPLAY_LINE_4,
                ALIGN_CENTER,
                GetLine4Content(slot_index, i).c_str(),
                NON_INVERT,
                force_update
            );

            // Set the fader and valuebar values
            if (send_index > -1) {
                faderport_channel->SetFaderValue(fader_value, force_update);
                faderport_channel->SetValueBarMode(
                    context->GetShiftChannelLeft()
                        ? VALUEBAR_MODE_FILL
                        : VALUEBAR_MODE_BIPOLAR
                );
                faderport_channel->SetValueBarValue(value_bar_value);
            } else {
                faderport_channel->SetFaderValue(0, force_update);
                faderport_channel->SetValueBarMode(VALUEBAR_MODE_FILL);
                faderport_channel->SetValueBarValue(0);
            }

            // Set the button values and color
            faderport_channel->SetTrackColor(color, faderport_channel);
            faderport_channel->SetSelectButtonValue(BTN_VALUE_ON, force_update);
            faderport_channel->SetMuteButtonValue(
                ButtonBlinkOnOff(
                    context->GetShiftChannelLeft() && DAW::GetTrackSendMute(
                        media_track, send_index, is_hardware_out),
                    DAW::GetTrackSendMute(media_track, send_index, is_hardware_out),
                    settings->GetDistractionFreeMode()),
                force_update
            );
            faderport_channel->SetSoloButtonValue(
                (context->GetShiftChannelLeft() && DAW::GetTrackSendMono(media_track, send_index, is_hardware_out))
                || (!context->GetShiftChannelLeft() && DAW::GetTrackSendPhase(
                        media_track, send_index, is_hardware_out))
                    ? BTN_VALUE_ON
                    : BTN_VALUE_OFF,
                force_update
            );
        }
    }

    void HandleSelectClick(const int index, const int value) override {
        if (value == 0) {
            return;
        }
        MediaTrack *media_track = navigator->GetTrackByIndex(index);

        /**
         * Set add_send_mode when right shift and select are engaged.
         * If add_send_mode is set, regardless the shift keys, we will reset the add_send_mode
         */
        if (context->GetShiftChannelLeft()) {
            if (context->GetAddSendReceiveMode() == -1) {
                context->SetCurrentSelectedSendReceive(0);
                context->SetAddSendReceiveMode(index);
            } else {
                context->SetAddSendReceiveMode(-1);
            }
            return;
        }

        if (context->GetAddSendReceiveMode() == index) {
            context->SetAddSendReceiveMode(-1);
        }

        if (context->GetShiftChannelRight()) {
            bool is_hardware_out;
            const int send_index = GetSendIndex(media_track, false, &is_hardware_out);
            RemoveTrackSend(media_track, is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND, send_index);
            return;
        }

        DAW::SetUniqueSelectedTrack(media_track);
    }

    void HandleMuteClick(const int index, const int value) override {
        if (value == 0) {
            return;
        }
        bool is_hardware_out;
        MediaTrack *media_track = navigator->GetTrackByIndex(index);
        const int send_index = GetSendIndex(media_track, false, &is_hardware_out);

        if (context->GetShiftChannelLeft()) {
            DAW::SetNextTrackSendMode(media_track, send_index, is_hardware_out);
        } else {
            DAW::ToggleTrackSendMute(media_track, send_index, is_hardware_out);
        }
    }

    void HandleSoloClick(const int index, const int value) override {
        if (value == 0) {
            return;
        }

        bool is_hardware_out;
        MediaTrack *media_track = navigator->GetTrackByIndex(index);
        const int send_index = GetSendIndex(media_track, false, &is_hardware_out);

        if (context->GetShiftChannelLeft()) {
            DAW::ToggleTrackSendMono(media_track, send_index, is_hardware_out);
        } else {
            DAW::ToggleTrackSendPhase(media_track, send_index, is_hardware_out);
        }
    }

    void HandleFaderTouch(const int index, const int value) override {
        MediaTrack *media_track = navigator->GetTrackByIndex(index);

        /**
         * Check if we have the proper conditions to continue with Single point automation
         * All pan related values (except for width) are displayed reversed.
         * Therefore some fo the values are inverted as well, to make it mork as it should
         */
        if (HasSinglePointAutomation(media_track, index, value)) {
            const int send_index = context->GetChannelManagerItemIndex(SendMode, nb_track_items[index] - 1);
            const std::string chunk_name = context->GetShiftLeft() ? "<PANENV" : "<VOLENV";
            double volume = 0.0;
            double pan = 0.0;

            // Get the value to write for the automation
            if (value > 0) {
                // We need to set it to read first to get the actual volume of the envelope
                SetTrackAutomationMode(media_track, AUTOMATION_READ);
                GetTrackSendUIVolPan(media_track, send_index, &volume, &pan);
                SetTrackAutomationMode(media_track, AUTOMATION_TRIM);
            } else {
                GetTrackSendUIVolPan(media_track, send_index, &volume, &pan);
            }

            HandleSinglePointAutomation(
                media_track,
                index,
                value,
                chunk_name,
                context->GetShiftLeft() ? pan : DB2SLIDER(VAL2DB(volume)),
                SPA_Send,
                send_index
            );
        }
    }

    void HandleFaderMove(const int index, const int msb, const int lsb) override {
        bool is_hardware_out;
        MediaTrack *media_track = navigator->GetTrackByIndex(index);
        const int send_index = GetSendIndex(media_track, false, &is_hardware_out);

        if (context->GetShiftChannelLeft()) {
            DAW::SetTrackSendPan(
                media_track,
                send_index,
                normalizedToPan(int14ToNormalized(msb, lsb)),
                is_hardware_out
            );
        } else {
            DAW::SetTrackSendVolume(
                media_track,
                send_index,
                int14ToVol(msb, lsb),
                is_hardware_out
            );
        }
    }
};

#endif
