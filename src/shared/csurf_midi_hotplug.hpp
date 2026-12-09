#pragma once

#include <cstdint>

// Keeps a FaderPort's MIDI connection in step with the hardware, so a surface
// switched on (or replugged) after REAPER has already started comes alive on
// its own instead of staying dark until the user re-applies it in Preferences.
//
// Kept free of REAPER types on purpose: the same production state machine is
// driven by a fake host in tests/midi_hotplug_test.cpp.
class ReaSonusMidiHotplug {
public:
    struct Host {
        virtual ~Host() = default;

        // Does REAPER currently list the configured device(s) as present?
        virtual bool DevicesPresent() = 0;

        // Does this surface currently hold usable MIDI handles?
        virtual bool Connected() = 0;

        // Release the handles. Must not transmit: the device may be gone.
        virtual void Disconnect() = 0;

        // Open the handles, re-initialise the surface and restore its state.
        // Returns whether the surface is live afterwards.
        virtual bool Connect() = 0;

        // Make REAPER rescan its MIDI hardware. Until it does, a device that
        // appeared after startup is not in its device list at all, so no amount
        // of looking will find it.
        virtual void RequestRescan() = 0;
    };

    struct Timing {
        // How often presence is examined.
        uint32_t poll = 1000;
        // Grace period after a hardware change, so the burst of notifications a
        // single plug event produces collapses into one rescan.
        uint32_t settle = 1500;
        // Where the platform reports no hardware changes, how often to rescan
        // while the surface is dark. 0 disables it.
        uint32_t blindRescan = 0;
    };

    ReaSonusMidiHotplug(Host &host, const Timing &timing) : host(host), timing(timing) {
    }

    // The OS reported that the MIDI setup changed.
    void HardwareChanged(const uint32_t now) {
        rescanPending = true;
        changedAt = now;
    }

    bool RescanPending() const { return rescanPending; }

    // Call once per surface Run().
    void Run(const uint32_t now) {
        if (rescanPending) {
            if (Elapsed(now, changedAt) < timing.settle) {
                return;
            }
            rescanPending = false;
            host.RequestRescan();
            // REAPER rebuilds its device list during that call; look at the
            // result on the next tick rather than inside it.
            lastPoll = now - timing.poll;
            lastBlindRescan = now;
            return;
        }

        if (Elapsed(now, lastPoll) < timing.poll) {
            return;
        }
        lastPoll = now;

        if (host.Connected()) {
            if (!host.DevicesPresent()) {
                host.Disconnect();
            }
            lastBlindRescan = now;
            return;
        }

        if (host.DevicesPresent()) {
            host.Connect();
            lastBlindRescan = now;
            return;
        }

        // Dark, and REAPER does not list the device. On a host that tells us
        // nothing about plug events, make REAPER look again now and then.
        if (timing.blindRescan != 0 && Elapsed(now, lastBlindRescan) >= timing.blindRescan) {
            lastBlindRescan = now;
            host.RequestRescan();
        }
    }

private:
    // Unsigned arithmetic, so a wrapping millisecond counter still yields the
    // right delta.
    static uint32_t Elapsed(const uint32_t now, const uint32_t then) { return now - then; }

    Host &host;
    Timing timing;
    bool rescanPending = false;
    uint32_t changedAt = 0;
    uint32_t lastPoll = 0;
    uint32_t lastBlindRescan = 0;
};
