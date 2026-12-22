// ReSharper disable CppRedundantParentheses
#include "csurf_daw.hpp"
#include <regex>
#include <string>
#include <utility>
#include <vector>
#include "csurf.h"
#include "csurf_plugin_utils.hpp"
#include "csurf_reasonus_settings.hpp"
#include "csurf_utils.hpp"

/************************************************************************
 * Track
 ************************************************************************/
void DAW::UnSelectAllTracks() {
    for (int i = 0; i < CountTracks(nullptr); i++) {
        MediaTrack *media_track = GetTrack(nullptr, i);
        SetTrackSelected(media_track, false);
    }
    MediaTrack *media_track = GetMasterTrack(nullptr);
    SetTrackSelected(media_track, false);
}

bool DAW::IsTrackArmed(MediaTrack *media_track) {
    int flagsOut;
    GetTrackState(media_track, &flagsOut);

    return hasBit(flagsOut, 6);
}

void DAW::ToggleTrackArmed(MediaTrack *media_track) {
    CSurf_SetSurfaceRecArm(
        media_track,
        CSurf_OnRecArmChange(media_track, static_cast<int>(!IsTrackArmed(media_track))),
        nullptr
    );
}

bool DAW::IsTrackMuted(MediaTrack *media_track) {
    int flagsOut;
    GetTrackState(media_track, &flagsOut);

    return hasBit(flagsOut, 3);
}

void DAW::ToggleTrackMuted(MediaTrack *media_track) {
    CSurf_SetSurfaceMute(
        media_track,
        CSurf_OnMuteChange(media_track, static_cast<int>(!IsTrackMuted(media_track))),
        nullptr
    );
}

void DAW::SetTrackMuted(MediaTrack *media_track, const bool mute) {
    CSurf_SetSurfaceMute(
        media_track,
        CSurf_OnMuteChange(media_track, static_cast<int>(mute)),
        nullptr
    );
}

bool DAW::IsTrackSoloed(MediaTrack *media_track) {
    int flagsOut;
    GetTrackState(media_track, &flagsOut);

    return hasBit(flagsOut, 4);
}

void DAW::ToggleTrackSoloed(MediaTrack *media_track) {
    CSurf_SetSurfaceSolo(
        media_track,
        CSurf_OnSoloChange(media_track, static_cast<int>(!IsTrackSoloed(media_track))),
        nullptr
    );
}

void DAW::SetTrackSoloUnique(MediaTrack *media_track) {
    Main_OnCommandEx(40340, 0, nullptr); // Track: Un-solo all tracks
    ToggleTrackSoloed(media_track);
}

bool DAW::IsTrackSelected(MediaTrack *media_track) {
    return ::IsTrackSelected(media_track);
}

void DAW::ToggleTrackSelected(MediaTrack *media_track) {
    SetTrackSelected(media_track, !IsTrackSelected(media_track));
}

void DAW::SetUniqueSelectedTrack(MediaTrack *media_track) {
    if (media_track != nullptr) {
        UnSelectAllTracks();
        SetTrackSelected(media_track, true);
        CSurf_OnSelectedChange(media_track, 1); // this will automatically update the surface
        if (!::IsTrackVisible(media_track, true)) {
            SetMixerScroll(media_track);
        }
    }
}

void DAW::SetSelectedTracksRange(MediaTrack *media_track) {
    int const index = static_cast<int>(GetMediaTrackInfo_Value(media_track, "IP_TRACKNUMBER"));
    const int selected_track_count = CountSelectedTracks(nullptr);
    const int first_index = static_cast<int>(
        GetMediaTrackInfo_Value(GetSelectedTrack(nullptr, 0), "IP_TRACKNUMBER")
    );
    const int last_index = static_cast<int>(
        GetMediaTrackInfo_Value(GetSelectedTrack(nullptr, selected_track_count - 1), "IP_TRACKNUMBER")
    );
    const int start_index = index < first_index
                                ? index
                                : index < last_index // NOLINT(*-avoid-nested-conditional-operator)
                                      ? last_index
                                      : first_index;
    const int end_index = index < first_index ? first_index : index;

    for (int i = start_index - 1; i < end_index; i++) {
        MediaTrack *selectable_track = GetTrack(nullptr, i);
        SetTrackSelected(selectable_track, true);
    }
}

bool DAW::IsTrackParent(MediaTrack *media_track) {
    return toBool(GetMediaTrackInfo_Value(media_track, "I_FOLDERDEPTH"));
}

bool DAW::IsTrackPinned(MediaTrack *media_track) {
    return toBool(GetMediaTrackInfo_Value(media_track, "B_TCPPIN"));
}

bool DAW::IsTrackVisible(MediaTrack *media_track) {
    return toBool(GetMediaTrackInfo_Value(media_track, "B_SHOWINMIXER"));
}

void DAW::SetMixerTrackVisible(MediaTrack *media_track, const bool visible) {
    SetMediaTrackInfo_Value(media_track, "B_SHOWINMIXER", toDouble(visible));
}

void DAW::SetTCPTrackVisible(MediaTrack *media_track, const bool visible) {
    SetMediaTrackInfo_Value(media_track, "B_SHOWINTCP", toDouble(visible));
}

int DAW::GetTrackPanMode(MediaTrack *media_track) {
    int panMode = 0;
    double pan1 = 0.0;
    double pan2 = 0.0;

    GetTrackUIPan(media_track, &pan1, &pan2, &panMode);

    if (panMode < PAN_MODE_STEREO_PAN) {
        return PAN_MODE_BALANCE_PAN;
    }
    return panMode;
}

void DAW::SetTrackPan1(MediaTrack *media_track, const double value) {
    CSurf_SetSurfacePan(media_track, CSurf_OnPanChange(media_track, value, false), nullptr);
}

void DAW::SetTrackPan2(MediaTrack *media_track, const double value) {
    SetMediaTrackInfo_Value(media_track, "D_WIDTH", CSurf_OnWidthChange(media_track, value, false));
}

std::string DAW::GetTrackName(MediaTrack *media_track) {
    if (media_track == nullptr) {
        return "";
    }

    char trackName[256]; // NOLINT(*-avoid-c-arrays)
    ::GetTrackName(media_track, trackName, sizeof(trackName));

    return {trackName};
}

std::string DAW::GetTrackIndex(MediaTrack *media_track) {
    return std::to_string(static_cast<int>(GetMediaTrackInfo_Value(media_track, "IP_TRACKNUMBER")));
}

std::string DAW::GetTrackInputName(MediaTrack *media_track) {
    int const input_code = static_cast<int>(GetMediaTrackInfo_Value(media_track, "I_RECINPUT"));

    if (hasBit(input_code, 12)) {
        char midi_device_name[256]; // NOLINT(*-avoid-c-arrays)
        int const midi_device_id = (input_code >> 5) & ((1 << 6) - 1);
        GetMIDIInputName(midi_device_id, midi_device_name, sizeof(midi_device_name));

        if (midi_device_name[0] == '\0') {
            return "";
        }

        return {midi_device_name};
    }

    // ReSharper disable once CppRedundantParentheses
    int const input_channel = input_code & ((1 << 5) - 1);
    const char *input_name = GetInputChannelName(input_channel);

    if (input_name == nullptr) {
        return "";
    }

    return {input_name};
}

std::string DAW::GetTrackMonitorMode(MediaTrack *media_track) {
    int const monitor_mode = static_cast<int>(GetMediaTrackInfo_Value(media_track, "I_RECMON"));

    switch (monitor_mode) {
        case 0:
            return "Mon: OFF";

        case 1:
            return "Mon: ON";

        case 2:
            return "Mon: AUTO";

        default:
            return "";
    }
}

std::string DAW::GetTrackRecordingMode(MediaTrack *media_track) {
    const int recording_mode = static_cast<int>(GetMediaTrackInfo_Value(media_track, "I_RECMODE"));

    switch (recording_mode) {
        case 0:
            return "Rec inp";

        case 1:
            return "Rec Stereo";

        case 2:
            return "Rec None";

        case 3:
            return "Rec St Comp";

        case 4:
            return "Rec Midi";

        case 5:
            return "Rec Mono";

        case 6:
            return "Rec Mn Comp";

        case 7:
            return "Rec Midi Od";

        case 8:
            return "Rec Midi Rep";

        default:
            return "";
    }
}

bool DAW::GetTrackPhase(MediaTrack *media_track) {
    return static_cast<bool>(GetMediaTrackInfo_Value(media_track, "B_PHASE"));
}

int DAW::GetTrackAutomationMode(MediaTrack *media_track) {
    return static_cast<int>(GetMediaTrackInfo_Value(media_track, "I_AUTOMODE"));
}

ButtonColor DAW::GetTrackColor(MediaTrack *media_track) {
    ButtonColor color{};
    int red = 0x7f;
    int green = 0x7f;
    int blue = 0x7f;

    const int track_color = ::GetTrackColor(media_track);
    if (track_color != 0) {
        ColorFromNative(track_color, &red, &green, &blue);
    }
    color.SetColor(red / 2, green / 2, blue / 2);

    return color;
}

double DAW::GetTrackPeakInfo(MediaTrack *media_track) {
    if (media_track != nullptr) {
        return (Track_GetPeakInfo(media_track, 0) + Track_GetPeakInfo(media_track, 1)) / 2;
    }
    return 0.0;
}

int DAW::GetTrackSurfacePeakInfo(MediaTrack *media_track) {
    return static_cast<int>(volToNormalized(GetTrackPeakInfo(media_track)) * 127.0);
}

double DAW::GetTrackVolume(MediaTrack *media_track) {
    double volume;
    double pan1 = 0.0;
    GetTrackUIVolPan(media_track, &volume, &pan1);

    return volume;
}

void DAW::SetTrackVolume(MediaTrack *media_track, const double value) {
    CSurf_SetSurfaceVolume(media_track, CSurf_OnVolumeChange(media_track, value, false), nullptr);
}

double DAW::GetTrackPan1(MediaTrack *media_track) {
    double pan1 = 0.0;
    double pan2 = 0.0;
    int pan_mode = 0;

    GetTrackUIPan(media_track, &pan1, &pan2, &pan_mode);

    return pan1;
}

double DAW::GetTrackPan2(MediaTrack *media_track) {
    double pan1 = 0.0;
    double pan2 = 0.0;
    int pan_mode = 0;

    GetTrackUIPan(media_track, &pan1, &pan2, &pan_mode);

    return pan2;
}

/************************************************************************
 * Track FX
 ************************************************************************/
bool DAW::TrackHasFx(MediaTrack *media_track) {
    bool has_fx = false;
    char plugin_name[256]; // NOLINT(*-avoid-c-arrays)

    for (int i = 0; i < TrackFX_GetCount(media_track); i++) {
        TrackFX_GetFXName(media_track, i, plugin_name, std::size(plugin_name));
        has_fx = PluginUtils::IsPluginFX(plugin_name);
        if (has_fx) {
            break;
        }
    }

    return has_fx;
}

bool DAW::HasTrackFx(MediaTrack *media_track, const int fxIndex) {
    char plugin_name[256] = ""; // NOLINT(*-avoid-c-arrays)
    return TrackFX_GetFXName(media_track, fxIndex, plugin_name, std::size(plugin_name));
}

std::string DAW::GetOrigTrackFxName(MediaTrack *media_track, const int fxIndex) {
    char plugin_name[256] = ""; // NOLINT(*-avoid-c-arrays)
    if (!TrackFX_GetFXName(media_track, fxIndex, plugin_name, std::size(plugin_name))) {
        return "No FX";
    }

    return plugin_name;
}

std::string DAW::GetTrackFxName(MediaTrack *media_track, const int fxIndex, const bool full) {
    char plugin_name[256] = ""; // NOLINT(*-avoid-c-arrays)
    if (!TrackFX_GetFXName(media_track, fxIndex, plugin_name, std::size(plugin_name))) {
        return "No FX";
    }

    if (full) {
        return PluginUtils::StripPluginNamePrefixes(plugin_name);
    }

    return PluginUtils::ExtractPluginName(plugin_name);
}

std::string DAW::GetTrackFxType(MediaTrack *media_track, const int fxIndex) {
    char plugin_name[256] = ""; // NOLINT(*-avoid-c-arrays)

    if (!TrackFX_GetFXName(media_track, fxIndex, plugin_name, std::size(plugin_name))) {
        return "No FX";
    }

    const std::vector<std::string> plugin_name_parts = split(plugin_name, PREFIX_SEPARATOR);

    if (plugin_name_parts.size() > 1) {
        return toLowerCase(plugin_name_parts.at(0));
    }

    return "unknown";
}

std::string DAW::GetTrackFxDeveloper(MediaTrack *media_track, const int fxIndex) {
    char plugin_name[256] = ""; // NOLINT(*-avoid-c-arrays)

    if (!TrackFX_GetFXName(media_track, fxIndex, plugin_name, std::size(plugin_name))) {
        return "No Dev";
    }

    return PluginUtils::ExtractDeveloperName(plugin_name);
}

bool DAW::GetTrackFxEnabled(MediaTrack *media_track, const int fxIndex) {
    return TrackFX_GetEnabled(media_track, fxIndex);
}

bool DAW::GetTrackFxOffline(MediaTrack *media_track, const int fxIndex) {
    return TrackFX_GetOffline(media_track, fxIndex);
}

std::string DAW::GetTrackFxSurfaceEnabled(MediaTrack *media_track, const int fxIndex) {
    return TrackFX_GetEnabled(media_track, fxIndex) ? "Enabled" : "Bypassed";
}

bool DAW::GetTrackFxPanelOpen(MediaTrack *media_track, const int fxIndex) {
    if (TrackFX_GetCount(media_track) < 1 && fxIndex < 0x1000000) {
        return false;
    }
    return TrackFX_GetOpen(media_track, fxIndex);
}

bool DAW::GetTrackFxBypassed(MediaTrack *media_track) {
    return !toBool(GetMediaTrackInfo_Value(media_track, "I_FXEN"));
}

void DAW::ToggleTrackFxBypass(MediaTrack *media_track) {
    if (GetTrackFxBypassed(media_track)) {
        SetMediaTrackInfo_Value(media_track, "I_FXEN", 1.0);
    } else {
        SetMediaTrackInfo_Value(media_track, "I_FXEN", 0.0);
    }
}

int DAW::GetTrackFxCount(MediaTrack *media_track, const bool slots) {
    const int fx_count = TrackFX_GetCount(media_track);

    if (!slots || fx_count < 1) {
        return fx_count;
    }

    char slot_index[256] = "";
    TrackFX_GetNamedConfigParm(media_track, fx_count - 1, "chain_index_to_slot", slot_index, sizeof slot_index);

    return std::stoi(slot_index) + 1;
}

int DAW::GetTrackFxIndexBySlotIndex(MediaTrack *media_track, const int _slot_index) {
    const int fx_count = TrackFX_GetCount(media_track);
    char slot_index[256] = "";
    int fx_index = -1;

    for (auto i = 0; i < fx_count; i++) {
        TrackFX_GetNamedConfigParm(media_track, i, "chain_index_to_slot", slot_index, sizeof slot_index);
        const int index = std::stoi(slot_index);

        if (index == _slot_index) {
            fx_index = i;
            break;
        }
        if (index == -1 && i == _slot_index) {
            fx_index = i;
            break;
        }
    }

    return fx_index;
}

bool DAW::SlotHasNoBypassedTrackFx(const int _slot_index) {
    bool result = true;

    for (int i = 0; i < GetNumTracks(); i++) {
        MediaTrack *media_track = GetTrack(nullptr, i);
        const int plugin_index = GetTrackFxIndexBySlotIndex(media_track, _slot_index);

        if (plugin_index > -1 && GetTrackFxEnabled(media_track, plugin_index)) {
            result = false;
            break;
        }
    }

    return result;
}

void DAW::ToggleTrackFxBypassForSlot(int _slot_index) {
    double new_value = 0;

    if (SlotHasNoBypassedTrackFx(_slot_index)) {
        new_value = 1.0;
    }

    for (int i = 0; i < GetNumTracks(); i++) {
        MediaTrack *media_track = GetTrack(nullptr, i);

        const int plugin_index = GetTrackFxIndexBySlotIndex(media_track, _slot_index);

        if (plugin_index == -1) {
            continue;
        }

        TrackFX_SetEnabled(media_track, plugin_index, new_value > 0);
    }
}

/************************************************************************
 * Track FX Param
 ************************************************************************/
std::string DAW::GetTrackFxParamName(MediaTrack *media_track, const int fx_index, const int param) {
    char param_name[256] = ""; // NOLINT(*-avoid-c-arrays)

    if (TrackFX_GetParamName(media_track, fx_index, param, param_name, std::size(param_name))) {
        return param_name;
    }

    return "No FX";
}

std::string DAW::GetTrackFxFormattedParamValue(MediaTrack *media_track, const int fx_index, const int param) {
    char param_name[256] = ""; // NOLINT(*-avoid-c-arrays)

    if (TrackFX_GetFormattedParamValue(media_track, fx_index, param, param_name, std::size(param_name))) {
        return param_name;
    }

    return "No FX";
}

int DAW::GetTrackFxParamNbSteps(MediaTrack *media_track, const int fx_index, const int param) {
    int nb_steps = 1;
    double step_out;
    double _dummy;
    bool is_toggle;

    if (TrackFX_GetParameterStepSizes(media_track, fx_index, param, &step_out, &_dummy, &_dummy, &is_toggle)) {
        if (step_out > 0) {
            nb_steps = static_cast<int>(std::lround(1.0 / step_out)) + 1;
        }
    }

    return nb_steps;
}

void DAW::SetTrackFXParamUntouched(MediaTrack *media_track, const int fx_index) {
    TrackFX_SetNamedConfigParm(media_track, fx_index, "last_touched", "-1");
}

TrackEnvelope *DAW::GetTrackFXEnvelope(
    MediaTrack *media_track,
    const int plugin_index,
    const int plugin_param_index,
    const double position,
    const double value,
    const std::string &device
) {
    auto *env = GetFXEnvelope(media_track, plugin_index, plugin_param_index, true);

    if (env == nullptr) {
        return nullptr;
    }

    InitializeEnvelope(env, position, value, device);

    return env;
}

/************************************************************************
 * Track Receive
 ************************************************************************/
bool DAW::HasTrackReceive(MediaTrack *media_track, const int receive) {
    return GetSetTrackSendInfo(media_track, SEND_MODE_RECEIVE, receive, "P_SRCTRACK", nullptr) != nullptr;
}

std::string DAW::GetTrackReceiveSrcName(MediaTrack *media_track, const int receive) {
    auto *src_track = static_cast<MediaTrack *>(
        GetSetTrackSendInfo(media_track, SEND_MODE_RECEIVE, receive, "P_SRCTRACK", nullptr)
    );

    if (src_track != nullptr) {
        return GetTrackName(src_track);
    }

    return "No Source";
}

int DAW::GetTrackReceiveMode(MediaTrack *media_track, const int receive) {
    return static_cast<int>(GetTrackSendInfo_Value(media_track, SEND_MODE_RECEIVE, receive, "I_SENDMODE"));
}

std::string DAW::GetTrackSurfaceReceiveMode(MediaTrack *media_track, const int receive) {
    return GetSendModeString(GetTrackReceiveMode(media_track, receive));
}

int DAW::GetTrackReceiveAutoMode(MediaTrack *media_track, const int receive) {
    return static_cast<int>(GetTrackSendInfo_Value(media_track, SEND_MODE_RECEIVE, receive, "I_AUTOMODE"));
}

std::string DAW::GetTrackSurfaceReceiveAutoMode(MediaTrack *media_track, const int receive) {
    return GetAutomationString(GetTrackReceiveAutoMode(media_track, receive));
}

bool DAW::GetTrackReceiveMute(MediaTrack *media_track, const int receive) {
    bool receive_mute = false;
    GetTrackReceiveUIMute(media_track, receive, &receive_mute);

    return receive_mute;
}

void DAW::ToggleTrackReceiveMute(MediaTrack *media_track, const int receive) {
    SetTrackSendInfo_Value(
        media_track,
        SEND_MODE_RECEIVE,
        receive,
        "B_MUTE",
        toDouble(!GetTrackReceiveMute(media_track, receive))
    );
}

bool DAW::GetTrackReceivePhase(MediaTrack *media_track, const int receive) {
    return toBool(GetTrackSendInfo_Value(media_track, SEND_MODE_RECEIVE, receive, "B_PHASE"));
}

void DAW::ToggleTrackReceivePhase(MediaTrack *media_track, const int receive) {
    SetTrackSendInfo_Value(
        media_track,
        SEND_MODE_RECEIVE,
        receive,
        "B_PHASE",
        toDouble(!GetTrackReceivePhase(media_track, receive))
    );
}

bool DAW::GetTrackReceiveMono(MediaTrack *media_track, const int receive) {
    return toBool(GetTrackSendInfo_Value(media_track, SEND_MODE_RECEIVE, receive, "B_MONO"));
}

void DAW::ToggleTrackReceiveMono(MediaTrack *media_track, const int receive) {
    SetTrackSendInfo_Value(
        media_track,
        SEND_MODE_RECEIVE,
        receive, "B_MONO",
        toDouble(!GetTrackReceiveMono(media_track, receive))
    );
}

int DAW::GetNextTrackReceiveMode(MediaTrack *media_track, const int receive) {
    return sendModes.at((GetTrackReceiveMode(media_track, receive) + 1) % 4);
}

void DAW::SetNextTrackReceiveMode(MediaTrack *media_track, const int receive) {
    SetTrackSendInfo_Value(
        media_track,
        SEND_MODE_RECEIVE,
        receive,
        "I_SENDMODE",
        GetNextTrackReceiveMode(media_track, receive)
    );
}

void DAW::SetTrackReceiveVolume(MediaTrack *media_track, const int receive, const double volume) {
    SetTrackSendInfo_Value(
        media_track,
        SEND_MODE_RECEIVE,
        receive,
        "D_VOL",
        CSurf_OnRecvVolumeChange(media_track, receive, volume, false)
    );
}

void DAW::SetTrackReceivePan(MediaTrack *media_track, const int receive, const double pan) {
    SetTrackSendInfo_Value(
        media_track,
        SEND_MODE_RECEIVE,
        receive,
        "D_PAN",
        CSurf_OnRecvPanChange(media_track, receive, pan, false)
    );
}

bool DAW::HasTrackSend(MediaTrack *media_track, const int send) {
    return GetSetTrackSendInfo(media_track, SEND_MODE_SEND, send, "P_DESTTRACK", nullptr) != nullptr;
}

bool DAW::HasTrackHardwareOut(MediaTrack *media_track, const int send) {
    return GetSetTrackSendInfo(media_track, SEND_MODE_HARDWARE, send, "P_DESTTRACK", nullptr) == nullptr;
}

std::string DAW::GetTrackSendName(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    char buffer[256]; // NOLINT(*-avoid-c-arrays)
    int hardware_count = 0;

    if (send < 0) {
        return "No Send";
    }

    if (!is_hardware_out) {
        hardware_count = GetTrackNumSends(media_track, SEND_MODE_HARDWARE);
    }

    if (::GetTrackSendName(media_track, send + hardware_count, buffer, sizeof buffer)) {
        return buffer;
    }

    return "No Dest";
}

bool DAW::TrackHasSendOrHardware(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    char buffer[256]; // NOLINT(*-avoid-c-arrays)
    int hardware_count = 0;

    if (send < 0) {
        return false;
    }

    if (!is_hardware_out) {
        hardware_count = GetTrackNumSends(media_track, SEND_MODE_HARDWARE);
    }

    if (::GetTrackSendName(media_track, send + hardware_count, buffer, sizeof buffer)) {
        return true;
    }

    return false;
}

int DAW::GetTrackSendCount(MediaTrack *media_track, const bool slots) {
    const int sends_count = GetTrackNumSends(media_track, SEND_MODE_SEND);
    const int hardware_count = GetTrackNumSends(media_track, SEND_MODE_HARDWARE);

    if (!slots || (sends_count + hardware_count) < 1) {
        return sends_count + hardware_count;
    }

    return GetTrackNumSends(media_track, 0x10000000);
}

int DAW::GetTrackSendIndexBySlotIndex(
    MediaTrack *media_track,
    const int _slot_index,
    const bool add_hardware,
    bool *is_hardware_out
) {
    const int hardware_count = GetTrackNumSends(media_track, SEND_MODE_HARDWARE);
    const int sends_count = GetTrackNumSends(media_track, SEND_MODE_SEND);
    int send_index = -1;
    *is_hardware_out = false;

    for (auto i = 0; i < hardware_count; i++) {
        const int hardware_slot_index = static_cast<int>(GetTrackSendInfo_Value(
            media_track,
            SEND_MODE_HARDWARE,
            i,
            "I_SLOT_HINT"
        ));

        if (hardware_slot_index == _slot_index) {
            send_index = i;
            break;
        }

        if (hardware_slot_index == -1 && i == _slot_index) {
            send_index = i;
            break;
        }
    }

    if (send_index != -1) {
        *is_hardware_out = true;
        return send_index;
    }

    for (auto i = 0; i < sends_count; i++) {
        const int send_slot_index = static_cast<int>(GetTrackSendInfo_Value(
            media_track,
            SEND_MODE_SEND,
            i,
            "I_SLOT_HINT"
        ));

        if (send_slot_index == _slot_index) {
            send_index = i + (add_hardware ? hardware_count : 0);
            break;
        }
        if (send_slot_index == -1 && (i + hardware_count) == _slot_index) {
            send_index = i + (add_hardware ? hardware_count : 0);
            break;
        }
    }

    return send_index;
}

bool DAW::SlotHasNoMutedSend(const int _slot_index) {
    bool result = true;
    bool is_hardware_out;

    for (int i = 0; i < GetNumTracks(); i++) {
        MediaTrack *media_track = GetTrack(nullptr, i);
        const int send_index = GetTrackSendIndexBySlotIndex(media_track, _slot_index, true, &is_hardware_out);

        if (send_index > -1 && GetTrackSendMute(media_track, send_index, is_hardware_out)) {
            result = false;
            break;
        }
    }

    return result;
}

void DAW::ToggleSendMuteForSlot(int _slot_index) {
    double new_value = 0;

    if (SlotHasNoMutedSend(_slot_index)) {
        new_value = 1.0;
    }

    for (int i = 0; i < GetNumTracks(); i++) {
        MediaTrack *media_track = GetTrack(nullptr, i);
        bool is_hardware_out = false;

        const int send_index = GetTrackSendIndexBySlotIndex(media_track, _slot_index, false, &is_hardware_out);

        if (send_index == -1) {
            continue;
        }

        SetTrackSendInfo_Value(
            media_track,
            is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
            send_index,
            "B_MUTE",
            new_value
        );
    }
}

int DAW::GetTrackSendMode(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    return static_cast<int>(GetTrackSendInfo_Value(
        media_track,
        is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
        send,
        "I_SENDMODE"
    ));
}

int DAW::GetTrackSendAutoMode(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    return static_cast<int>(GetTrackSendInfo_Value(
        media_track,
        is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
        send,
        "I_AUTOMODE"
    ));
}

std::string DAW::GetTrackSurfaceSendMode(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    if (GetTrackSendName(media_track, send, false) == "No Dest") {
        return "";
    }

    return GetSendModeString(GetTrackSendMode(media_track, send, is_hardware_out));
}

std::string DAW::GetTrackSurfaceSendAutoMode(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    return GetAutomationString(GetTrackSendAutoMode(media_track, send, is_hardware_out));
}

bool DAW::GetTrackSendMute(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    return toBool(GetTrackSendInfo_Value(
        media_track,
        is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
        send,
        "B_MUTE"
    ));
}

void DAW::ToggleTrackSendMute(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    SetTrackSendInfo_Value(
        media_track,
        is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
        send,
        "B_MUTE",
        toDouble(!GetTrackSendMute(media_track, send, is_hardware_out))
    );
}

bool DAW::GetTrackSendPhase(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    return toBool(GetTrackSendInfo_Value(
        media_track,
        is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
        send,
        "B_PHASE"
    ));
}

void DAW::ToggleTrackSendPhase(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    SetTrackSendInfo_Value(
        media_track,
        is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
        send,
        "B_PHASE",
        toDouble(!GetTrackSendPhase(media_track, send, is_hardware_out))
    );
}

bool DAW::GetTrackSendMono(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    if (is_hardware_out) {
        return false;
    }

    return toBool(GetTrackSendInfo_Value(media_track, SEND_MODE_SEND, send, "B_MONO"));
}

void DAW::ToggleTrackSendMono(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    if (is_hardware_out) {
        return;
    }

    SetTrackSendInfo_Value(
        media_track,
        SEND_MODE_SEND,
        send,
        "B_MONO",
        toDouble(!GetTrackSendMono(media_track, send, is_hardware_out))
    );
}

int DAW::GetNextTrackSendMode(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    return sendModes[(GetTrackSendMode(media_track, send, is_hardware_out) + 1) % 4];
}

void DAW::SetNextTrackSendMode(MediaTrack *media_track, const int send, const bool is_hardware_out) {
    SetTrackSendInfo_Value(
        media_track,
        is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
        send,
        "I_SENDMODE",
        GetNextTrackSendMode(media_track, send, is_hardware_out)
    );
}

void DAW::SetTrackSendVolume(MediaTrack *media_track, const int send, const double volume, const bool is_hardware_out) {
    SetTrackSendInfo_Value(
        media_track,
        is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
        send,
        "D_VOL",
        volume
    );
}

void DAW::SetTrackSendPan(MediaTrack *media_track, const int send, const double pan, const bool is_hardware_out) {
    SetTrackSendInfo_Value(
        media_track,
        is_hardware_out ? SEND_MODE_HARDWARE : SEND_MODE_SEND,
        send,
        "D_PAN",
        pan
    );
}

TrackEnvelope *DAW::GetTrackSendEnvelope(
    MediaTrack *media_track,
    const int send_index,
    const double position,
    const std::string &chunk_name,
    const double value,
    const std::string &device
) {
    // turn the default double return value into a proper Envelope pointer
    // As a double can not be sacted to a TrackEnvelope pointer instant, we have to cast it to an int pointer type first
    const auto envelope_pointer = static_cast<uintptr_t>(
        GetTrackSendInfo_Value(media_track, SEND_MODE_SEND, send_index, ("P_ENV:" + chunk_name).c_str())
    );
    auto *env = reinterpret_cast<TrackEnvelope *>(envelope_pointer);

    if (env == nullptr) {
        return nullptr;
    }

    InitializeEnvelope(env, position, value, device);

    return env;
}

TrackEnvelope *DAW::GetTrackEnvelopeByChunkName(
    MediaTrack *media_track,
    const double position,
    const std::string &chunk_name,
    const double value,
    const std::string &device
) {
    TrackEnvelope *env = ::GetTrackEnvelopeByChunkName(media_track, chunk_name.c_str());

    /**
     * No envelope found, so return nothing
     */
    if (env == nullptr) {
        return nullptr;
    }

    InitializeEnvelope(env, position, value, device);

    return env;
}

std::string DAW::GetEnvelopeChunk(TrackEnvelope *env) {
    std::string envelope_chunk;
    char chunk_buffer[16384]; // NOLINT(*-avoid-c-arrays)
    char *ptr = chunk_buffer;
    int chunk_size = sizeof(chunk_buffer);
    const int chunk_tok = realloc_cmd_register_buf(&ptr, &chunk_size); // allocate ptr and return initial ptr/size

    if (GetEnvelopeStateChunk(env, chunk_buffer, chunk_size, false)) {
        envelope_chunk = chunk_buffer;
    }
    realloc_cmd_clear(chunk_tok); // don't need you anymore

    return envelope_chunk;
}

void DAW::InitializeEnvelope(TrackEnvelope *env, const double position, const double value, const std::string &device) {
    if (env == nullptr) {
        return;
    }

    /**
     * If the envelope has no points, we add the initial point
     * We do need this this to overwrite the visibility and active flag.
     * Without a point, an envelope is invalid and will never get set to active
     */
    if (CountEnvelopePoints(env) == 0) {
        InsertEnvelopePoint(env, position, value, device);
    }

    /**
     * Now we're going to read the envelope chunk and set visibility and active to true
     */
    std::string envelope_chunk = GetEnvelopeChunk(env);

    // If Active or Visibe ois set to `0`, we set both to `1`
    if (
        envelope_chunk.rfind("ACT 0") != std::string::npos
        || envelope_chunk.rfind("VIS 0") != std::string::npos
        || envelope_chunk.rfind("ARM 0") != std::string::npos
    ) {
        replace(envelope_chunk, "ACT 0", "ACT 1");
        replace(envelope_chunk, "VIS 0", "VIS 1");
        replace(envelope_chunk, "ARM 0", "ARM 1");

        if (!SetEnvelopeStateChunk(env, envelope_chunk.c_str(), false)) {
            MB("Something went wrong while setting the envelope to visible and active", "ReaSonus Error", MB_TYPE_OK);
        }
    }
}

void DAW::DisableEnvelope(TrackEnvelope *env) {
    std::string envelope_chunk = GetEnvelopeChunk(env);

    // If Active is set to `0`, we set it to `1`
    if (envelope_chunk.rfind("ACT 1") != std::string::npos) {
        replace(envelope_chunk, "ACT 1", "ACT 0");

        if (!SetEnvelopeStateChunk(env, envelope_chunk.c_str(), false)) {
            MB("Something went wrong while disabling the envelope", "ReaSonus Error", MB_TYPE_OK);
        }
    }
}

void DAW::EnableEnvelope(TrackEnvelope *env) {
    std::string envelope_chunk = GetEnvelopeChunk(env);

    // If Active is set to `0`, we set it to `1`
    if (envelope_chunk.rfind("ACT 0") != std::string::npos) {
        replace(envelope_chunk, "ACT 0", "ACT 1");

        if (!SetEnvelopeStateChunk(env, envelope_chunk.c_str(), false)) {
            MB("Something went wrong while enabling the envelope", "ReaSonus Error", MB_TYPE_OK);
        }
    }
}

int DAW::GetDefaultAutomationPointShape() {
    const int defenvs = GetIntConfigVar("defenvs");
    return defenvs >> 16;
}

int DAW::GetSliderMaxVolume() {
    return GetDoubleConfigVar("slidermaxv");
}

void DAW::InsertEnvelopePoint(
    TrackEnvelope *env,
    const double position,
    const double value,
    const std::string &device
) {
    const bool overwrite_point_shape = ReaSonusSettings::GetInstance(device)->OverwriteAutomationPointShape();
    bool sort = false;
    int point_shape;
    double tension = 0.5;

    if (overwrite_point_shape) {
        point_shape = ReaSonusSettings::GetInstance(device)->GetAutomationPointShape();
        tension = ReaSonusSettings::GetInstance(device)->GetAutomationSingleBezierTension();
    } else {
        point_shape = GetDefaultAutomationPointShape();
    }

    ::InsertEnvelopePoint(env, position, value, point_shape, tension, true, &sort);
}

int DAW::GetProjectTimeMode() {
    int size = 0;
    int time_mode_index = projectconfig_var_getoffs("projtimemode2", &size);

    const int *time_mode2_ptr_ = static_cast<int *>(projectconfig_var_addr(nullptr, time_mode_index));
    int val = *time_mode2_ptr_;

    if (val == -1) {
        time_mode_index = projectconfig_var_getoffs("projtimemode", &size);

        const int *time_mode2_ptr = static_cast<int *>(projectconfig_var_addr(nullptr, time_mode_index));
        val = *time_mode2_ptr;
    }

    // This will get rid of all the second measure data
    return val & 255;
}

int DAW::GetProjectMeasureOffset() {
    int const time_mode_index = projectconfig_var_getoffs("projmeasoffs", nullptr);
    const int *timeMode2Ptr_ = static_cast<int *>(projectconfig_var_addr(nullptr, time_mode_index));
    int const val = *timeMode2Ptr_;

    return val;
}

double DAW::GetProjectTimeOffset() {
    int const time_mode_index = projectconfig_var_getoffs("projtimeoffs", nullptr);
    double const *timeMode2Ptr_ = static_cast<double *>(projectconfig_var_addr(nullptr, time_mode_index));
    double const val = *timeMode2Ptr_;

    return val;
}

std::vector<std::string> DAW::GetTimeSegments(const double tpos, const int proj_time_mode) {
    char beat_time[128]; // NOLINT(*-avoid-c-arrays)
    std::vector<std::string> value;
    std::vector<std::string> hours;
    std::vector<std::string> mins;

    format_timestr_len(tpos, beat_time, sizeof beat_time, 0, proj_time_mode > -1 ? proj_time_mode : 2);

    switch (proj_time_mode) {
        case -1: // Ruler, will be converted to Beat
        case 1:  // Beats + Time
        case 2:  // Beats
        case 6:  // Beats Minimal
        case 10: // Measure fractions
            value = split(std::string(beat_time), ".");
            // The first 2 items are 0-based so need an extra 1
            value[0] = std::to_string(std::stoi(value[0]) + 1);
            value[1] = std::to_string(std::stoi(value[1]) + 1);
            break;

        case 0: // Minutes:Seconds
            hours = split(std::string(beat_time), ":");
            mins = split(hours[1], ".");
            value.push_back(hours.at(0));
            value.push_back(mins.at(0));
            value.push_back(mins.at(1));
            break;

        case 5: // Hours:Minutes:Seconds:Frames
            value = split(std::string(beat_time), ":");
            break;

        case 3: // Seconds
            value = split(std::string(beat_time), ".");
            break;

        case 4: // Samples
        case 8: // Absolute Frames
            value = cutString(beat_time, 3);
            break;
        default: ;
    }

    return value;
}

std::vector<std::string> DAW::GetProjectTime(const bool overwrite_time_code, const int new_time_code) {
    double play_position;
    double play_offset;
    double beat_length = 0;
    double _dummy2 = 0;
    int *_dummy = nullptr;

    int proj_time_mode = new_time_code;

    if (!overwrite_time_code) {
        proj_time_mode = GetProjectTimeMode();
    }

    const auto play_state = static_cast<PLAY_STATES>(GetPlayStateEx(nullptr));
    bool const is_playing = hasBit(play_state, 0);

    if (is_playing) {
        play_position = GetPlayPositionEx(nullptr);
    } else {
        play_position = GetCursorPositionEx(nullptr);
    }

    switch (proj_time_mode) {
        case -1:
        case 1:
        case 2:
            TimeMap_GetMeasureInfo(nullptr, 0, &_dummy2, &beat_length, _dummy, _dummy, &_dummy2);
            play_offset = TimeMap2_beatsToTime(nullptr, static_cast<int>(beat_length) * GetProjectMeasureOffset(),
                                               _dummy);
            break;

        default:
            play_offset = GetProjectTimeOffset();
    }

    return GetTimeSegments(play_position + play_offset, proj_time_mode);
}

bool DAW::ProjectExist() {
    return !GetProjectName().empty();
}

std::string DAW::GetProjectName() {
    char project_name_buffer[1024]; // NOLINT(*-avoid-c-arrays)
    ::GetProjectName(nullptr, project_name_buffer, sizeof project_name_buffer);
    const std::string project_name = project_name_buffer;

    return project_name;
}

bool DAW::MediaItemHasMidi(MediaItem *media_item) {
    bool has_midi = false;

    for (int i = 0; i < GetMediaItemNumTakes(media_item); i++) {
        MediaItem_Take *take = GetMediaItemTake(media_item, i);
        has_midi = TakeIsMIDI(take);

        if (has_midi) {
            break;
        }
    }

    return has_midi;
}

bool DAW::MediaItemHasAudio(MediaItem *media_item) {
    bool has_audio = false;

    for (int i = 0; i < GetMediaItemNumTakes(media_item); i++) {
        MediaItem_Take *take = GetMediaItemTake(media_item, i);
        has_audio = !TakeIsMIDI(take);

        if (has_audio) {
            break;
        }
    }

    return has_audio;
}

void DAW::EditSave() {
    Main_SaveProject(nullptr, false);
}

void DAW::EditUndo() {
    Undo_DoUndo2(nullptr);
}

void DAW::EditRedo() {
    Undo_DoRedo2(nullptr);
}

void DAW::SetTcpScroll(MediaTrack *media_track) {
    PreventUIRefresh(1);
    // Get the y position of the provided track relative to the top of the Arrange view
    int const track_tcpy = static_cast<int>(GetMediaTrackInfo_Value(media_track, "I_TCPY"));
    // Get the main window
    // ReSharper disable once CppLocalVariableMayBeConst
    HWND mainHWND = GetMainHwnd();
    // Get the Arrange view
    // ReSharper disable once CppLocalVariableMayBeConst
    HWND arrangeHWND = findWindowChildByID(mainHWND, 1000);
    // Get the scroll position and other data of the Arrange view
    int scroll_position;
    int scroll_pageSize;
    int scroll_min;
    int scroll_max;
    int scroll_track_pos;

    int const pinned_tracks_height = VersionHasFeature(FEATURE_PINNED_TRACKS) ? GetPinnedTracksHeight() : 0;
    const bool done = getWindowScrollInfo(arrangeHWND, "v", &scroll_position, &scroll_pageSize, &scroll_min,
                                          &scroll_max,
                                          &scroll_track_pos);

    if (done) {
        // Set the new Arrange scroll position
        setWindowScrollPos(arrangeHWND, "v", track_tcpy + scroll_position - pinned_tracks_height);
    }

    PreventUIRefresh(-1);
}

int DAW::GetPinnedTracksHeight() {
    int pinned_height = 0;

    for (int i = 0; i < GetNumTracks(); i++) {
        MediaTrack *media_track = GetTrack(nullptr, i);
        if (IsTrackPinned(media_track)) {
            pinned_height += static_cast<int>(GetMediaTrackInfo_Value(media_track, "I_TCPH"));
        }
    }
    // Return the actual height plus the gap
    return pinned_height + 10;
}

bool DAW::VersionHasFeature(const Features feature) {
    double const current_version = std::stod(GetAppVersion());

    return current_version >= feature_versions[feature];
}

bool DAW::TrackIsVcaLead(MediaTrack *media_track) {
    return GetSetTrackGroupMembership(media_track, "VOLUME_VCA_LEAD", 0, -1) > 0;
}

//**************************************************************************************************************
// *  Group Related
// *************************************************************************************************************/
void DAW::GetTrackGroupsBySection(MediaTrack *media_track, std::vector<int> &groups, const std::string &group_section) {
    const int track_groups = GetSetTrackGroupMembership(media_track, group_section.c_str(), 0, -1);
    groups.clear();

    for (int i = 0; i < 32; ++i) {
        if (track_groups & (1u << i)) {
            // Group indices are 1-based, so we add 1
            groups.push_back(i + 1);
        }
    }
}

void DAW::GetVcaLeadTrackGroups(MediaTrack *media_track, std::vector<int> &vca_lead_groups) {
    GetTrackGroupsBySection(media_track, vca_lead_groups, "VOLUME_VCA_LEAD");
}

bool DAW::TrackIsInGroups(MediaTrack *media_track, std::vector<int> &groups) {
    bool in_groups = false;
    std::vector<int> vca_follow_tracks;
    GetTrackGroupsBySection(media_track, vca_follow_tracks, "VOLUME_VCA_FOLLOW");

    for (const auto group: vca_follow_tracks) {
        if (std::find(groups.begin(), groups.end(), group) != groups.end()) {
            in_groups = true;
            break;
        }
    }

    return in_groups;
}

//**************************************************************************************************************
// *  Ext State related methods
// *************************************************************************************************************/
std::string DAW::GetExtState(const std::string &key, std::string default_value) {
    return HasExtState(EXT_STATE_SECTION, key.c_str())
               ? ::GetExtState(EXT_STATE_SECTION, key.c_str())
               : std::move(default_value);
}

int DAW::GetExtState(const std::string &key, const int default_value) {
    return HasExtState(EXT_STATE_SECTION, key.c_str())
               ? std::stoi(::GetExtState(EXT_STATE_SECTION, key.c_str()))
               : default_value;
}

void DAW::SetExtState(const std::string &key, const std::string &value, const bool persist) {
    ::SetExtState(EXT_STATE_SECTION, key.c_str(), value.c_str(), persist);
}

void DAW::SetExtState(const std::string &key, const int value, const bool persist) {
    ::SetExtState(EXT_STATE_SECTION, key.c_str(), std::to_string(value).c_str(), persist);
}
