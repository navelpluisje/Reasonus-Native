#include "csurf_context.hpp"
#include <array>
#include <map>

#include "csurf.h"
#include "csurf_context_resources.hpp"
#include "csurf_daw.hpp"
#include "csurf_reasonus_settings.hpp"
#include "csurf_utils.hpp"
#include "reaper_plugin.h"
#include "reaper_plugin_functions.h"

int CSurf_Context::MOMENTARY_TIMEOUT = 500;

CSurf_Context::CSurf_Context(const int nbChannels) : nb_channels(nbChannels) {
    if (nbChannels == 1) {
        device = FP_V2;
    } else {
        device = FP_8;
    }
    settings = ReaSonusSettings::GetInstance(device);
    shift_left = false;
    last_touched_fx_mode = false;
    shift_left_locked = false;
    shift_right = false;
    shift_right_locked = false;
    arm = false;
    show_time_code = false;
    master_fader_mode = false;
    pan_push_mode_pan = true;
    pan_fader_mode = false;
    fader_disabled = false;
    plugin_edit_plugin_id = 0;
    plugin_edit_param_id = 0;
    plugin_edit_track = nullptr;
    transport_seek_speed = 0;
    vca_spill_mode_track_index = -1;
    vca_spill_multi_mode = false;

    channel_mode = TrackMode;
    single_point_automation = false;
}

/**************************************************************************
 * Modifiers
 **************************************************************************/
void CSurf_Context::SetShiftLeft(const bool val) {
    if (settings->GetSwapShiftButtons()) {
        shift_right = val;
    } else {
        shift_left = val;
    }
}

void CSurf_Context::SetShiftLeftLocked(const bool val) {
    if (settings->GetSwapShiftButtons()) {
        shift_right_locked = val;
    } else {
        shift_left_locked = val;
    }
}

bool CSurf_Context::GetShiftChannelLeft() const {
    if (!shift_left_locked) {
        return shift_left;
    }

    return !shift_left;
}

bool CSurf_Context::GetShiftLeft() const {
    return shift_left;
}

void CSurf_Context::SetShiftRight(const bool val) {
    if (settings->GetSwapShiftButtons()) {
        shift_left = val;
    } else {
        shift_right = val;
    }
}

void CSurf_Context::SetShiftRightLocked(const bool val) {
    if (settings->GetSwapShiftButtons()) {
        shift_left_locked = val;
    } else {
        shift_right_locked = val;
    }
}

bool CSurf_Context::GetShiftChannelRight() const {
    if (!shift_right_locked) {
        return shift_right;
    }

    return !shift_right;
}

bool CSurf_Context::GetShiftRight() const {
    return shift_right;
}

void CSurf_Context::SetArm(const bool val) {
    arm = val;
}

bool CSurf_Context::GetArm() const {
    return arm;
}

/**************************************************************************
 * Pan mode
 **************************************************************************/
void CSurf_Context::SetPanEncoderMode(const PanEncoderMode val) {
    pan_encoder_mode = val;
}

PanEncoderMode CSurf_Context::GetPanEncoderMode() const {
    return pan_encoder_mode;
}

/**************************************************************************
 * Display the timecode
 **************************************************************************/
void CSurf_Context::SetShowTimeCode(const bool value) {
    show_time_code = value;
}

void CSurf_Context::ToggleShowTimeCode() {
    show_time_code = !show_time_code;
}

bool CSurf_Context::GetShowTimeCode() const {
    return show_time_code;
}

/**************************************************************************
 * Last touched Fx param control
 **************************************************************************/
void CSurf_Context::ToggleLastTouchedFxMode() {
    SetLastTouchedFxMode(!last_touched_fx_mode);
}

void CSurf_Context::SetLastTouchedFxMode(const bool value) {
    if (value) {
        master_fader_mode = false;
        pan_fader_mode = false;
    }
    last_touched_fx_mode = value;
}

bool CSurf_Context::GetLastTouchedFxMode() const {
    return last_touched_fx_mode;
}

/**************************************************************************
 * Master Fader mode
 **************************************************************************/
void CSurf_Context::ToggleMasterFaderMode() {
    SetMasterFaderMode(!master_fader_mode);
}

void CSurf_Context::SetMasterFaderMode(const bool value) {
    if (value) {
        last_touched_fx_mode = false;
        pan_fader_mode = false;
    }
    master_fader_mode = value;
}

bool CSurf_Context::GetMasterFaderMode() const {
    if (nb_channels > 1) {
        return master_fader_mode && settings->GetMasterFaderModeEnabled();
    }

    return master_fader_mode;
}

/**************************************************************************
 * Pan Fader mode for the V2
 **************************************************************************/
void CSurf_Context::SetPanFaderMode(const bool value) {
    if (value) {
        last_touched_fx_mode = false;
        master_fader_mode = false;
    }
    pan_fader_mode = value;
}

bool CSurf_Context::GetPanFaderMode() const {
    return pan_fader_mode;
}

/**************************************************************************
 * Number of device channels
 **************************************************************************/
void CSurf_Context::SetNbChannels(const int count) {
    nb_channels = count;
}

int CSurf_Context::GetNbChannels() const {
    return last_touched_fx_mode ? nb_channels - 1 : nb_channels;
}

int CSurf_Context::GetNbBankChannels() const {
    if (last_touched_fx_mode
        || master_fader_mode
        || (vca_spill_mode_track_index > -1 && !IsVcaSpillMultiMode())
    ) {
        return nb_channels - 1;
    }

    if (IsVcaSpillMultiMode()) {
        return nb_channels - settings->GetVcaSpillModeMultiLeadCount();
    }

    return nb_channels;
}

int CSurf_Context::GetNbVcaFollowBankChannels() const {
    const int vca_lead_track_count = IsVcaSpillMultiMode() ? settings->GetVcaSpillModeMultiLeadCount() : 1;
    return nb_channels - vca_lead_track_count;
}

void CSurf_Context::TogglePanPushMode() {
    pan_push_mode_pan = !pan_push_mode_pan;
}

void CSurf_Context::ResetPanPushMode() {
    pan_push_mode_pan = true;
}

bool CSurf_Context::GetPanPushMode() const {
    return pan_push_mode_pan;
}

/**************************************************************************
 * Channel manager Item
 **************************************************************************/
void CSurf_Context::UpdateChannelManagerItemIndex(const ChannelMode mode, const int val) {
    val < 0
        ? DecrementChannelManagerItemIndex(mode, abs(val))
        : IncrementChannelmanagerItemIndex(mode, val);
}

void CSurf_Context::IncrementChannelmanagerItemIndex(const ChannelMode mode, const int val) {
    if (
        channel_manager_item_index[mode] + val + (channel_manager_type == Hui ? 0 : nb_channels) <
        channel_manager_items_count[mode]
    ) {
        channel_manager_item_index[mode] += val;
    }
}

void CSurf_Context::DecrementChannelManagerItemIndex(const ChannelMode mode, const int val) {
    if (channel_manager_item_index[mode] - val >= 0) {
        channel_manager_item_index[mode] -= val;
    }
}

void CSurf_Context::ResetChannelManagerItemIndex(const ChannelMode mode) {
    channel_manager_item_index[mode] = 0;
}

int CSurf_Context::GetChannelManagerItemIndex(const ChannelMode mode) {
    return channel_manager_item_index[mode];
}

int CSurf_Context::GetChannelManagerItemIndex(const ChannelMode mode, const int max) {
    return max < channel_manager_item_index[mode] ? max : channel_manager_item_index[mode];
}

void CSurf_Context::SetChannelManagerItemsCount(const ChannelMode mode, const int count) {
    channel_manager_items_count[mode] = count;
}

void CSurf_Context::ResetChannelManagerItemsCount(const ChannelMode mode) {
    channel_manager_items_count[mode] = 0;
}

int CSurf_Context::GetPluginMaxGroupCount() {
    return 1024;
}

/**************************************************************************
 * Channel modes
 **************************************************************************/
bool CSurf_Context::IsChannelMode(const ChannelMode _channelMode) const {
    return channel_mode == _channelMode;
}

void CSurf_Context::SetChannelMode(const ChannelMode _channelMode) {
    previous_channel_mode = channel_mode;
    channel_mode = _channelMode;
}

ChannelMode CSurf_Context::GetChannelMode() const {
    return channel_mode;
}

ChannelMode CSurf_Context::GetPreviousChannelMode() const {
    return previous_channel_mode;
}

void CSurf_Context::SetPreviousPluginChannelMode(const ChannelMode _channelMode) {
    previous_plugin_channel_mode = _channelMode;
}

ChannelMode CSurf_Context::GetPreviousPluginChannelMode() const {
    return previous_plugin_channel_mode;
}

void CSurf_Context::SetPluginEditTrack(MediaTrack *track) {
    plugin_edit_track = track;
}

MediaTrack *CSurf_Context::GetPluginEditTrack() const {
    return plugin_edit_track;
}

void CSurf_Context::SetPluginEditPluginId(const int pluginId) {
    plugin_edit_plugin_id = pluginId;
}

int CSurf_Context::GetPluginEditPluginId() const {
    return plugin_edit_plugin_id;
}

void CSurf_Context::SetPluginEditParamId(const int pluginId) {
    plugin_edit_param_id = pluginId;
}

int CSurf_Context::GetPluginEditParamId() const {
    return plugin_edit_param_id;
}

/**************************************************************************
 * Add Send mode
 **************************************************************************/
void CSurf_Context::SetAddSendReceiveMode(const int value) {
    add_send_receive_mode = value;
}

int CSurf_Context::GetAddSendReceiveMode() const {
    return add_send_receive_mode;
}

void CSurf_Context::SetCurrentSelectedSendReceive(const int value) {
    current_selected_send_receive = minmax(0, value, CountTracks(nullptr) - 1);
}

void CSurf_Context::IncrementCurrentSelectedSendReceive() {
    SetCurrentSelectedSendReceive(current_selected_send_receive + 1);
}

void CSurf_Context::DecrementCurrentSelectedSendReceive() {
    SetCurrentSelectedSendReceive(current_selected_send_receive - 1);
}

int CSurf_Context::GetCurrentSelectedSendReceive() const {
    return current_selected_send_receive;
}

/**************************************************************************
 * Channel manager type
 **************************************************************************/
void CSurf_Context::SetChannelManagerType(const ChannelManagerType type) {
    channel_manager_type = type;
}

void CSurf_Context::SetFaderDisabled(const bool value) {
    fader_disabled = value;
}

bool CSurf_Context::GetFaderDisabled() const {
    return fader_disabled;
}

/**************************************************************************
 * Single Point Automation
 **************************************************************************/
void CSurf_Context::SetSinglePointAutomation(const bool value) {
    single_point_automation = value;
}

bool CSurf_Context::IsSinglePointAutomationEnabled() const {
    return single_point_automation;
}

/**************************************************************************
 * Settings
 **************************************************************************/
std::string CSurf_Context::GetSetting(const std::string &group, const std::string &key) const {
    return settings->GetSetting(group, key);
}

std::array<int, 4> CSurf_Context::GetDisplayLineValues() const {
    return settings->GetTrackDisplayLineValues();
}

std::array<int, 4> CSurf_Context::GetDisplayAlignValues() const {
    return settings->GetTrackDisplayAlignValues();
}

std::array<int, 4> CSurf_Context::GetDisplayInvertValues() const {
    return settings->GetTrackDisplayInvertValues();
}

/**************************************************************************
* Transport Seek Speed
**************************************************************************/
int CSurf_Context::GetTransportSeekSpeed() const {
    return transport_seek_speed;
}

void CSurf_Context::StartTransportSeek() {
    transport_seek_speed = DAW::GetExtState(EXT_STATE_SEEK_SPEED, settings->GetTransportFwdRwdDefaultTempo());
}

void CSurf_Context::StopTransportSeek() {
    DAW::SetExtState(EXT_STATE_SEEK_SPEED, transport_seek_speed, false);
    transport_seek_speed = 0;
}

void CSurf_Context::SetTransportSeekSpeed(const int speed) {
    transport_seek_speed = min(speed, 10);
}

void CSurf_Context::IncrementTransportSeekSpeed() {
    transport_seek_speed = min(transport_seek_speed + 1, 10);
}

void CSurf_Context::DecrementTransportSeekSpeed() {
    transport_seek_speed = max(transport_seek_speed - 1, 1);
}

// **************************************************************************
// * VCA Spill Mode
// **************************************************************************/

void CSurf_Context::SetVcaSpillModeTrackIndex(const int track_index, const bool skip_history) {
    if (!vca_spill_multi_mode && vca_spill_mode_track_index == track_index) {
        // If we have no history, reset. Otherwise, we get the last item from the history
        if (vca_spill_mode_lead_history.empty() || skip_history) {
            if (!vca_spill_mode_lead_history.empty()) {
                vca_spill_mode_lead_history.clear();
            }

            vca_spill_mode_track_index = -1;
            return;
        }

        vca_spill_mode_track_index = vca_spill_mode_lead_history.back();
        vca_spill_mode_lead_history.pop_back();
        return;
    }

    if (!vca_spill_multi_mode && vca_spill_mode_track_index > -1) {
        vca_spill_mode_lead_history.push_back(vca_spill_mode_track_index);
    }
    vca_spill_mode_track_index = track_index;
}

void CSurf_Context::ToggleVcaSpillMultiMode() {
    vca_spill_multi_mode = !vca_spill_multi_mode;

    if (!vca_spill_multi_mode) {
        vca_spill_mode_track_index = -1;
        vca_spill_multi_mode = false;

        if (!vca_spill_mode_lead_history.empty()) {
            vca_spill_mode_lead_history.clear();
        }
    }
}

bool CSurf_Context::IsVcaSpillMultiMode() const {
    return vca_spill_multi_mode;
}

bool CSurf_Context::HasSelectedVcaSpillModeTrack() const {
    return vca_spill_mode_track_index > -1;
}

int CSurf_Context::GetSelectedVcaSpillModeTrack() const {
    return vca_spill_mode_track_index;
}
