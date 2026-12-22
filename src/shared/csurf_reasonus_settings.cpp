#include "csurf_reasonus_settings.hpp"
#include <array>
#include <utility>

#include "csurf_daw.hpp"
#include "reaper_plugin_functions.h"
#include "../shared/csurf_utils.hpp"

ReaSonusSettings::ReaSonusSettings(std::string _device) {
    device = std::move(_device);
    const mINI::INIFile file(GetReaSonusIniPath(device));
    ReadAndCreateIni(settings);
}

void ReaSonusSettings::UpdateSettings() {
    ReadAndCreateIni(settings);
}

void ReaSonusSettings::ReadAndCreateIni(mINI::INIStructure &data) const {
    const mINI::INIFile file(GetReaSonusIniPath(device));

    if (!file.read(data)) {
        RecursiveCreateDirectory(createPathName({std::string(GetResourcePath()), "ReaSonus", "Plugins"}).c_str(), 0);
        for (auto setting: shared_settings) {
            data[setting.at(0)][setting.at(1)] = setting.at(2);
        }

        if (device == FP_V2) {
            for (auto setting: fp_v2_settings) {
                data[setting.at(0)][setting.at(1)] = setting.at(2);
            }
        }
        if (device == FP_8) {
            for (auto setting: fp_8_settings) {
                data[setting.at(0)][setting.at(1)] = setting.at(2);
            }
        }
        if (!file.generate(data, true)) {
            MB("Error while creating the ini file. Please contact via the forum", "ReaSonus Error", MB_TYPE_OK);
        }
    } else {
        ValidateReaSonusIni(file, data);
    }
    file.read(data);
}

void ReaSonusSettings::ValidateReaSonusIni(const mINI::INIFile &file, mINI::INIStructure &data) const {
    bool has_missing_settings = false;

    for (auto setting: shared_settings) {
        if (!data[setting.at(0)].has(setting.at(1))) {
            data[setting.at(0)][setting.at(1)] = setting.at(2);
            has_missing_settings = true;
        }
    }

    if (device == FP_V2) {
        for (auto setting: fp_v2_settings) {
            if (!data[setting.at(0)].has(setting.at(1))) {
                data[setting.at(0)][setting.at(1)] = setting.at(2);
                has_missing_settings = true;
            }
        }
    }

    if (device == FP_8) {
        for (auto setting: fp_8_settings) {
            if (!data[setting.at(0)].has(setting.at(1))) {
                data[setting.at(0)][setting.at(1)] = setting.at(2);
                has_missing_settings = true;
            }
        }
    }

    if (has_missing_settings) {
        file.write(data, true);
    }
}

void ReaSonusSettings::SetSetting(const std::string &group, const std::string &key, const std::string &value) {
    settings[group][key] = value;
}

void ReaSonusSettings::SetSetting(const std::string &group, const std::string &key, const bool value) {
    settings[group][key] = value ? "1" : "0";
}

void ReaSonusSettings::SetSetting(const std::string &group, const std::string &key, const double value) {
    settings[group][key] = std::to_string(value);
}

void ReaSonusSettings::SetSetting(const std::string &group, const std::string &key, const int value) {
    settings[group][key] = std::to_string(value);
}

void ReaSonusSettings::SetAndSaveSetting(const std::string &group, const std::string &key, const std::string &value) {
    SetSetting(group, key, value);
    StoreSettings();
}

void ReaSonusSettings::SetFunction(
    const std::string &index,
    const std::string &value,
    const FunctionTypes function_type
) {
    SetSetting(GetFunctionType(function_type), index, value);
}

void ReaSonusSettings::SetAndSaveFuntion(
    const std::string &key,
    const std::string &value,
    const FunctionTypes function_types
) {
    SetFunction(key, value, function_types);
    StoreSettings();
}

std::string ReaSonusSettings::GetSetting(const std::string &group, const std::string &key, std::string default_value) {
    if (settings.has(group) && settings[group].has(key)) {
        return settings[group][key];
    }

    return default_value;
}

std::string ReaSonusSettings::GetFunction(const std::string &key, const FunctionTypes function_type) {
    return GetSetting(GetFunctionType(function_type), key, "0");
}

bool ReaSonusSettings::StoreSettings() {
    const mINI::INIFile file(GetReaSonusIniPath(device));

    if (!file.write(settings, true)) {
        MB("Error while writing the settings file", "ReaSonus Settings Error", MB_TYPE_OK);
        return false;
    }

    return true;
}

/**
 * Settings for all devices
 */
bool ReaSonusSettings::GetMuteSoloMomentary() {
    return settings["surface"]["mute-solo-momentary"] == "1";
}

/**
 * Settings for the FaderPort 8 & 16
 */
bool ReaSonusSettings::GetDisablePluginControl() {
    return settings["surface"]["disable-plugins"] == "1";
}

bool ReaSonusSettings::GetUntouchAfterLearn() {
    return settings["surface"]["erase-last-param-after-learn"] == "1";
}

bool ReaSonusSettings::GetMasterFaderModeEnabled() {
    return settings["surface"]["master-fader-mode"] == "1";
}

bool ReaSonusSettings::GetSwapShiftButtons() {
    return settings["surface"]["swap-shift-buttons"] == "1";
}

bool ReaSonusSettings::GetFaderReset() {
    return settings["surface"]["fader-reset"] == "1";
}

bool ReaSonusSettings::GetOverwriteTimeCode() {
    return settings["surface"]["overwrite-time-code"] == "1";
}

int ReaSonusSettings::GetSurfaceTimeCode() {
    return stoi(settings["surface"]["time-code"]);
}

bool ReaSonusSettings::GetDistractionFreeMode() {
    return settings["surface"]["distraction-free"] == "1";
}

int ReaSonusSettings::GetTrackColorBrightness() {
    return stoi(settings["surface"]["track-color-brightness"]);
}

double ReaSonusSettings::GetTrackColorBrightnessPercentage() {
    return stoi(settings["surface"]["track-color-brightness"]) / 100.0;
}

bool ReaSonusSettings::GetLatchPreviewActionEnabled() {
    return settings["surface"]["latch-preview-action"] == "1";
}

int ReaSonusSettings::GetLatchPreviewActionCode() {
    return stoi(settings["surface"]["latch-preview-action-code"]);
}

int ReaSonusSettings::GetpluginStepSize() {
    return stoi(settings["surface"]["plugin-step-size"]);
}

bool ReaSonusSettings::HasPluginInputControl() {
    return stoi(settings["surface"]["plugin-has-input-control"]) > 0;
}

int ReaSonusSettings::GetTrackDisplay() {
    return stoi(settings["displays"]["track"]);
}

std::array<int, 4> ReaSonusSettings::GetTrackDisplayLineValues() {
    return ConvertDisplayValues(settings["displays"]["track-lines"]);
}

std::array<int, 4> ReaSonusSettings::GetTrackDisplayAlignValues() {
    return ConvertDisplayValues(settings["displays"]["track-alignment"]);
}

std::array<int, 4> ReaSonusSettings::GetTrackDisplayInvertValues() {
    return ConvertDisplayValues(settings["displays"]["track-invert"]);
}

int ReaSonusSettings::GetTrackValueBarMode() {
    return stoi(settings["displays"]["track-value-bar-mode"]);
}

int ReaSonusSettings::GetTrackValueBarValue() {
    return stoi(settings["displays"]["track-value-bar-value"]);
}

int ReaSonusSettings::GetSendDisplayValueSend() {
    return stoi(settings["displays"]["send-value-send"]);
}

int ReaSonusSettings::GetSendDisplayValueHardware() {
    return stoi(settings["displays"]["send-value-hardware"]);
}

int ReaSonusSettings::GetSurface() {
    return stoi(settings["surface"]["surface"]);
}

int ReaSonusSettings::GetMidiInput() {
    return stoi(settings["surface"]["midiin"]);
}

int ReaSonusSettings::GetMidiOutput() {
    return stoi(settings["surface"]["midiout"]);
}

bool ReaSonusSettings::ShouldClearParamInput() {
    return stoi(settings["surface"]["plugin-map-param-clear"]) > 0;
}

bool ReaSonusSettings::PluginsShouldRespectSlots() {
    if (!DAW::VersionHasFeature(FEATURE_SLOTS)) {
        return false;
    }
    return stoi(settings["surface"]["plugin-respect-slots"]) > 0;
}

bool ReaSonusSettings::SendsShouldRespectSlots() {
    return stoi(settings["surface"]["sends-respect-slots"]) > 0;
}

int ReaSonusSettings::GetPluginMapDefaultColorMode() {
    return stoi(settings["surface"]["plugin-map-default-color-mode"]);
}

bool ReaSonusSettings::ShouldMultiFilterApplyInstant() {
    return stoi(settings["surface"]["instant-multi-select-filter"]) > 0;
}

std::vector<int> ReaSonusSettings::GetPluginColorPalette() {
    return splitToInt(settings["surface"]["reasonus-color-palette"], ",");
}

bool ReaSonusSettings::ShouldMuteMasterOnFwdRwd() {
    return stoi(settings["surface"]["mute-master-on-fwd-rwd"]) > 0;
}

bool ReaSonusSettings::ShouldStartWithTrackSendMode() {
    return stoi(settings["surface"]["start-with-track-send-mode"]) > 0;
}

bool ReaSonusSettings::ShouldStartWithTrackPluginMode() {
    return stoi(settings["surface"]["start-with-track-plugin-mode"]) > 0;
}

int ReaSonusSettings::GetTransportFwdRwdButtonTapAction() {
    return stoi(settings["surface"]["transport-fwd-rwd-button-tap"]);
}

int ReaSonusSettings::GetTransportFwdRwdButtonHoldAction() {
    return stoi(settings["surface"]["transport-fwd-rwd-button-hold"]);
}

int ReaSonusSettings::GetTransportFwdRwdDefaultTempo() {
    return stoi(settings["surface"]["transport-fwd-rwd-default-tempo"]);
}

bool ReaSonusSettings::VcaSpillModeEnabled() {
    return stoi(settings["surface"]["vca-spill-mode-enabled"]);
}

int ReaSonusSettings::GetVcaSpillModeMultiLeadCount() {
    return stoi(settings["surface"]["vca-spill-mode-multi-lead-count"]);
}

bool ReaSonusSettings::UseAutomationColors() {
    return settings["surface"]["use-automation-colors"] == "1";
}

std::vector<int> ReaSonusSettings::GetAutomationColors() {
    return splitToInt(settings["surface"]["automation-colors"], ",");
}

std::array<int, 7> ReaSonusSettings::GetAutomationColorsArray() {
    const std::vector<int> colors = splitToInt(settings["surface"]["automation-colors"], ",");
    std::array<int, 7> result{};

    for (int i = 0; i < 7; i++) {
        // A fallback for when there is no 7th color
        if (colors.size() == 6 && i == 6) {
            result[i] = stoi(automation_colors[6]);
        } else {
            result[i] = colors[i];
        }
    }
    return result;
}

int ReaSonusSettings::GetAutomationColor(const AutomationButtonIndex &type, const int fallback) {
    if (!UseAutomationColors()) {
        return fallback;
    }

    const auto colors = GetAutomationColorsArray();

    switch (type) {
        case AUTOMATION_BUTTON_LATCH:
            return colors[0];
        case AUTOMATION_BUTTON_TRIM:
            return colors[1];
        case AUTOMATION_BUTTON_OFF:
            return colors[2];
        case AUTOMATION_BUTTON_TOUCH:
            return colors[3];
        case AUTOMATION_BUTTON_WRITE:
            return colors[4];
        case AUTOMATION_BUTTON_READ:
            return colors[5];
        case AUTOMATION_SINGLE_POINT:
            return colors[6];
        default:
            return stoi(automation_colors[1]);
    }
}

bool ReaSonusSettings::UseAutomationSinglePoint() {
    return settings["surface"]["use-automation-single-point"] == "1";
}

bool ReaSonusSettings::OverwriteAutomationPointShape() {
    return settings["surface"]["overwrite-automation-point-shape"] == "1";
}

int ReaSonusSettings::GetAutomationPointShape() {
    return stoi(settings["surface"]["automation-point-shape"]);
}

double ReaSonusSettings::GetAutomationSingleBezierTension() {
    return stod(settings["surface"]["automation-single-bezier-tension"]);
}

bool ReaSonusSettings::GetAutomationSingleButtonBlink() {
    return settings["surface"]["automation-single-button-blink"] == "1";
}

/**
 * Settings for the FaderPort 2
 */
bool ReaSonusSettings::GetControlHiddenTracks() {
    return settings["surface"]["control-hidden-tracks"] == "1";
}

bool ReaSonusSettings::GetCanDisableFader() {
    return settings["surface"]["can-disable-fader"] == "1";
}

bool ReaSonusSettings::GetEndlessTrackScroll() {
    return settings["surface"]["endless-track-scroll"] == "1";
}

/**
 * Filters related
 */
int ReaSonusSettings::GetNumberOfFilters() {
    return stoi(settings["filters"]["nb-filters"]);
}

/**
 * @brief Create a new filter and return the index of the filter
 *
 * @return int The index of the newly created filter
 */
int ReaSonusSettings::AddNewFilter(const std::string &filter_name) {
    const std::string newKey = GenerateUniqueKey("filter_");

    settings["filters"][settings["filters"]["nb-filters"]] = newKey;
    settings["filters"]["nb-filters"] = std::to_string(GetNumberOfFilters() + 1);

    settings[newKey];
    settings[newKey]["name"] = filter_name;
    settings[newKey]["text"] = "";
    settings[newKey]["color"] = std::to_string(0x00ffffff);
    settings[newKey]["case-insensitive"] = "0";
    settings[newKey]["sibblings"] = "0";
    settings[newKey]["parents"] = "0";
    settings[newKey]["children"] = "0";
    settings[newKey]["top-level"] = "0";
    settings[newKey]["match-multiple"] = "0";

    return GetNumberOfFilters() - 1;
}

std::vector<std::string> ReaSonusSettings::GetFilterKeys() {
    std::vector<std::string> keys = {};
    keys.reserve(GetNumberOfFilters());

    for (int i = 0; i < GetNumberOfFilters(); i++) {
        keys.push_back(settings["filters"][std::to_string(i)]);
    }

    return keys;
}

bool ReaSonusSettings::UseFilterColor() {
    return settings["filters"]["use-custom-color"] == "1";
}

bool ReaSonusSettings::ProjectFiltersEnabled() {
    return settings["filters"]["project-filters"] == "1";
}

void ReaSonusSettings::UpdateFilter(const std::string &key, const mINI::INIMap<std::string> &filter) {
    settings[key] = filter;
}

void ReaSonusSettings::UpdateFilterOrder(const std::vector<std::string> &keys) {
    for (int i = 0; i < static_cast<int>(keys.size()); i++) {
        settings["filters"][std::to_string(i)] = keys[i];
    }
    settings["filters"]["nb-filters"] = std::to_string(keys.size());
}

void ReaSonusSettings::Removefilter(const std::string &key) {
    settings.remove(key);

    // Check if the key is in the vector and get its position
    // If we have a value, erase it from the vector
    std::vector<std::string> keys = GetFilterKeys();
    const auto itterator = std::find(keys.begin(), keys.end(), key);
    if (itterator != keys.end()) {
        keys.erase(itterator);
    }

    // Clear all the filters and create the new list
    for (int i = 0; i < GetNumberOfFilters(); i++) {
        settings["filters"].remove(std::to_string(i));
    }

    UpdateFilterOrder(keys);
}

std::string ReaSonusSettings::GetFilterKeyByIndex(const int index) {
    return settings["filters"][std::to_string(index)];
}

std::vector<std::string> ReaSonusSettings::GetFilterNames() {
    std::vector<std::string> names = {};
    names.reserve(GetNumberOfFilters());

    for (int i = 0; i < GetNumberOfFilters(); i++) {
        names.push_back(settings[settings["filters"][std::to_string(i)]]["name"]);
    }

    return names;
}

std::vector<int> ReaSonusSettings::GetFilterColors() {
    std::vector<int> colors = {};
    colors.reserve(GetNumberOfFilters());

    for (int i = 0; i < GetNumberOfFilters(); i++) {
        if (settings[settings["filters"][std::to_string(i)]].has("color")) {
            colors.push_back(stoi(settings[settings["filters"][std::to_string(i)]]["color"]));
        } else {
            colors.push_back(0x00ffffff);
        }
    }

    return colors;
}

mINI::INIMap<std::string> ReaSonusSettings::GetFilter(const std::string &key) {
    return settings[key];
}

mINI::INIMap<std::string> ReaSonusSettings::GetFilter(const int index) {
    return GetFilter(GetFilterKeyByIndex(index));
}

std::string ReaSonusSettings::GetFilterKeyByName(const std::string &name) {
    std::string filter_key;

    for (int i = 0; i < GetNumberOfFilters(); i++) {
        if (
            settings[settings["filters"][std::to_string(i)]]["name"] == name
        ) {
            filter_key = settings["filters"][std::to_string(i)];
            break;
        }
    }

    return filter_key;
}

std::array<int, 4> ReaSonusSettings::ConvertDisplayValues(const std::string &settings_value) {
    const std::string delimiter = ",";
    std::array<int, 4> value;

    if (!settings_value.empty()) {
        int start = 0;
        int index = 0;
        do {
            // Find the index of occurrence
            const int idx = static_cast<int>(settings_value.find(delimiter, start));
            if (idx == static_cast<int>(std::string::npos)) {
                break;
            }

            // If found add the substring till that
            // occurrence in the vector
            const int length = idx - start;
            value[index] = stoi(settings_value.substr(start, length));

            start += static_cast<int>(length + delimiter.size());
            index++;
        } while (true);

        value[index] = stoi(settings_value.substr(start));
    }

    return value;
}
