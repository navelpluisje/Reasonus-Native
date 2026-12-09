#include "csurf_link_parameter.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include "csurf.h"
#include <reaper_plugin_functions.h>

namespace {
    struct Target {
        MediaTrack *track = nullptr;
        MediaItem_Take *take = nullptr;
        int fx = -1;
        int param = -1;

        bool operator==(const Target &other) const {
            return track == other.track && take == other.take && fx == other.fx && param == other.param;
        }
    };

    double Read(const Target &target) {
        return target.take != nullptr
                   ? TakeFX_GetParamNormalized(target.take, target.fx, target.param)
                   : TrackFX_GetParamNormalized(target.track, target.fx, target.param);
    }

    void Write(const Target &target, const double value) {
        if (target.take != nullptr) {
            TakeFX_SetParamNormalized(target.take, target.fx, target.param, value);
        } else {
            TrackFX_SetParamNormalized(target.track, target.fx, target.param, value);
        }
    }

    bool Hovered(Target &target) {
        if (GetThingFromPoint == nullptr) {
            return false;
        }

        int x = 0;
        int y = 0;
        GetMousePosition(&x, &y);

        char thing[64] = {};
        MediaTrack *track = GetThingFromPoint(x, y, thing, sizeof(thing));
        if (track == nullptr) {
            return false;
        }

        // "fx_chain" is the chain window, showing its selected FX; "fx_<n>" is
        // the floating window of FX n.
        int fx = -1;
        if (strncmp(thing, "fx_chain", 8) == 0) {
            fx = TrackFX_GetChainVisible(track);
        } else if (strncmp(thing, "fx_", 3) == 0) {
            fx = atoi(thing + 3);
        }
        if (fx < 0) {
            return false;
        }

        // Fails outright for plug-ins that cannot report a hovered parameter.
        char hovered[32] = {};
        if (!TrackFX_GetNamedConfigParm(track, fx, "param_hovered", hovered, sizeof(hovered))) {
            return false;
        }

        const int param = atoi(hovered);
        if (hovered[0] == '\0' || param < 0) {
            return false;
        }

        target.track = track;
        target.fx = fx;
        target.param = param;
        return true;
    }

    bool LastTouched(Target &target) {
        if (GetTouchedOrFocusedFX != nullptr) {
            int track_index = -1;
            int item_index = -1;
            int take_index = -1;
            int fx = -1;
            int param = -1;
            if (!GetTouchedOrFocusedFX(0, &track_index, &item_index, &take_index, &fx, &param)) {
                return false;
            }

            MediaTrack *track = track_index < 0 ? GetMasterTrack(nullptr) : GetTrack(nullptr, track_index);
            if (track == nullptr) {
                return false;
            }

            if (item_index >= 0) {
                MediaItem *item = GetTrackMediaItem(track, item_index);
                target.take = item != nullptr ? GetMediaItemTake(item, take_index) : nullptr;
                if (target.take == nullptr) {
                    return false;
                }
            } else {
                target.track = track;
            }
            target.fx = fx;
            target.param = param;
            return true;
        }

        // REAPER before v7: track FX only.
        int track_number = -1;
        int fx = -1;
        int param = -1;
        if (!GetLastTouchedFX(&track_number, &fx, &param) || (track_number >> 16) != 0) {
            return false;
        }
        target.track = track_number == 0 ? GetMasterTrack(nullptr) : GetTrack(nullptr, track_number - 1);
        target.fx = fx;
        target.param = param;
        return target.track != nullptr;
    }

    // Normalized distance of one encoder detent.
    double StepFor(const Target &target, const bool fine, bool &is_toggle) {
        const double fallback = fine ? 0.002 : 0.01;
        is_toggle = false;
        if (target.track == nullptr) {
            return fallback;
        }

        double step = 0.0;
        double small_step = 0.0;
        double large_step = 0.0;
        if (!TrackFX_GetParameterStepSizes(
            target.track, target.fx, target.param, &step, &small_step, &large_step, &is_toggle
        )) {
            is_toggle = false;
            return fallback;
        }
        if (is_toggle) {
            return 1.0;
        }

        double minimum = 0.0;
        double maximum = 0.0;
        double middle = 0.0;
        TrackFX_GetParamEx(target.track, target.fx, target.param, &minimum, &maximum, &middle);
        const double chosen = fine && small_step > 0.0 ? small_step : step;
        if (chosen > 0.0 && maximum > minimum) {
            return chosen / (maximum - minimum);
        }
        return fallback;
    }

    // A stepped parameter snaps back to its current position when nudged by less
    // than one of its steps, and would never move. The un-snapped value is kept
    // here so consecutive detents add up until they cross into the next step.
    Target g_last;
    double g_accumulated = 0.0;
    double g_read_back = 0.0;
}

void ReaSonusLinkParameter::Nudge(const int detents, const bool fine) {
    if (detents == 0) {
        return;
    }

    Target target;
    if (!Hovered(target)) {
        target = Target();
        if (!LastTouched(target)) {
            return;
        }
    }

    bool is_toggle = false;
    const double step = StepFor(target, fine, is_toggle);
    if (is_toggle) {
        Write(target, detents > 0 ? 1.0 : 0.0);
        return;
    }

    const double current = Read(target);
    const bool continuing = target == g_last && std::fabs(current - g_read_back) < 1e-9;
    const double base = continuing ? g_accumulated : current;
    const double next = std::clamp(base + detents * step, 0.0, 1.0);

    Write(target, next);

    g_last = target;
    g_accumulated = next;
    g_read_back = Read(target);
}
