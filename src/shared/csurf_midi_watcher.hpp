#pragma once

#include <cstdint>

// Reports that the machine's MIDI setup changed: a device plugged, unplugged or
// switched on. A generation counter rather than a flag, so every surface sees
// each change exactly once without the surfaces having to agree on who clears
// it.
//
// Implemented on macOS with CoreMIDI. Where the platform tells us nothing,
// Available() is false and the surfaces fall back to making REAPER rescan now
// and then while they are dark.
class ReaSonusMidiWatcher {
public:
    // Idempotent; safe to call from each surface.
    static void Start();

    static void Shutdown();

    static bool Available();

    static uint32_t Generation();
};
