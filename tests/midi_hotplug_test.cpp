#include "../src/shared/csurf_midi_hotplug.hpp"
#include <cassert>
#include <cstdint>
#include <iostream>

struct FakeHost : ReaSonusMidiHotplug::Host {
    bool present = true;
    bool connected = true;
    bool connectSucceeds = true;
    int connects = 0, disconnects = 0, rescans = 0, presenceChecks = 0;

    bool DevicesPresent() override {
        ++presenceChecks;
        return present;
    }

    bool Connected() override { return connected; }

    void Disconnect() override {
        ++disconnects;
        connected = false;
    }

    bool Connect() override {
        ++connects;
        if (connectSucceeds && present) {
            connected = true;
        }
        return connected;
    }

    // REAPER only lists a device once it has rescanned, which is the whole
    // reason the rescan exists.
    void RequestRescan() override {
        ++rescans;
        present = hardwareAttached;
    }

    bool hardwareAttached = true;
};

namespace {
    const ReaSonusMidiHotplug::Timing WATCHED{1000, 1500, 0};
    const ReaSonusMidiHotplug::Timing BLIND{1000, 1500, 3000};

    // Drives Run() once per millisecond, the way a surface polled by REAPER
    // would, so throttling is exercised rather than assumed.
    void Advance(ReaSonusMidiHotplug &hotplug, uint32_t &now, const uint32_t ms) {
        for (uint32_t i = 0; i < ms; ++i) {
            hotplug.Run(++now);
        }
    }

    int scenarios = 0;

    void Scenario(const char *) { ++scenarios; }
}

int main() {
    // A healthy surface is left alone: no reopening, no closing, no rescanning.
    {
        Scenario("steady state");
        FakeHost host;
        ReaSonusMidiHotplug hotplug(host, WATCHED);
        uint32_t now = 10000;
        Advance(hotplug, now, 10000);
        assert(host.connects == 0 && host.disconnects == 0 && host.rescans == 0);
        assert(host.connected);
        // Polled on a 1 s cadence, not on every single Run().
        assert(host.presenceChecks >= 9 && host.presenceChecks <= 11);
    }

    // The surface started dark because the FaderPort was off, but REAPER does
    // list it now: it must come up without anyone touching Preferences.
    {
        Scenario("dark at startup, device listed");
        FakeHost host;
        host.connected = false;
        ReaSonusMidiHotplug hotplug(host, WATCHED);
        uint32_t now = 500000;
        Advance(hotplug, now, 1);
        assert(host.connects == 1 && host.connected);
        Advance(hotplug, now, 5000);
        assert(host.connects == 1 && host.disconnects == 0);
    }

    // The FaderPort is switched on after REAPER started. Until REAPER rescans,
    // the device is in no list at all, so a rescan has to come first.
    {
        Scenario("switched on after startup");
        FakeHost host;
        host.connected = false;
        host.present = false;
        host.hardwareAttached = true;
        ReaSonusMidiHotplug hotplug(host, WATCHED);
        uint32_t now = 1000;

        hotplug.HardwareChanged(now);
        assert(hotplug.RescanPending());

        // Nothing happens during the settle window.
        Advance(hotplug, now, 1400);
        assert(host.rescans == 0 && host.connects == 0);

        Advance(hotplug, now, 200);
        assert(host.rescans == 1 && !hotplug.RescanPending());

        // Presence is read after the rescan, not inside it, then it connects.
        Advance(hotplug, now, 1);
        assert(host.connects == 1 && host.connected);
        Advance(hotplug, now, 10000);
        assert(host.rescans == 1 && host.connects == 1 && host.disconnects == 0);
    }

    // One plug event produces a burst of CoreMIDI notifications; they must
    // collapse into a single rescan.
    {
        Scenario("notification burst");
        FakeHost host;
        host.connected = false;
        host.present = false;
        ReaSonusMidiHotplug hotplug(host, WATCHED);
        uint32_t now = 1000;

        for (int i = 0; i < 20; ++i) {
            hotplug.HardwareChanged(now);
            Advance(hotplug, now, 50);
        }
        Advance(hotplug, now, 2000);
        assert(host.rescans == 1);
        assert(host.connects == 1 && host.connected);
    }

    // Unplugged while live: drop the handles once and stay quiet, so nothing is
    // written to a port that is gone.
    {
        Scenario("unplugged while live");
        FakeHost host;
        ReaSonusMidiHotplug hotplug(host, WATCHED);
        uint32_t now = 7000;
        Advance(hotplug, now, 1500);
        host.present = false;
        host.hardwareAttached = false;
        Advance(hotplug, now, 1100);
        assert(host.disconnects == 1 && !host.connected);
        Advance(hotplug, now, 20000);
        assert(host.disconnects == 1 && host.connects == 0 && host.rescans == 0);
    }

    // Unplug then replug, twice over, must cycle cleanly.
    {
        Scenario("replug cycles");
        FakeHost host;
        ReaSonusMidiHotplug hotplug(host, WATCHED);
        uint32_t now = 100;
        Advance(hotplug, now, 1100);

        for (int cycle = 1; cycle <= 2; ++cycle) {
            host.hardwareAttached = false;
            host.present = false;
            hotplug.HardwareChanged(now);
            Advance(hotplug, now, 3000);
            assert(host.disconnects == cycle);
            assert(!host.connected);

            host.hardwareAttached = true;
            hotplug.HardwareChanged(now);
            Advance(hotplug, now, 3000);
            assert(host.connects == cycle);
            assert(host.connected);
        }
    }

    // With no hardware notifications there is nothing to react to, so a dark
    // surface makes REAPER look again on a slow cadence -- and stops the moment
    // the device turns up.
    {
        Scenario("blind rescan");
        FakeHost host;
        host.connected = false;
        host.present = false;
        host.hardwareAttached = false;
        ReaSonusMidiHotplug hotplug(host, BLIND);
        uint32_t now = 1;

        Advance(hotplug, now, 9500);
        const int rescansWhileDark = host.rescans;
        assert(rescansWhileDark >= 2 && rescansWhileDark <= 4);
        assert(host.connects == 0);

        host.hardwareAttached = true;
        Advance(hotplug, now, 4000);
        assert(host.connected && host.connects == 1);

        const int rescansAtConnect = host.rescans;
        Advance(hotplug, now, 20000);
        assert(host.rescans == rescansAtConnect);
    }

    // A watched surface never rescans on its own: that is automidireset's job
    // being made unnecessary, not duplicated on a timer.
    {
        Scenario("watched surface does not poll-rescan");
        FakeHost host;
        host.connected = false;
        host.present = false;
        host.hardwareAttached = false;
        ReaSonusMidiHotplug hotplug(host, WATCHED);
        uint32_t now = 1;
        Advance(hotplug, now, 60000);
        assert(host.rescans == 0 && host.connects == 0);
    }

    // The port is listed but will not open: keep trying, once per poll, without
    // ever reporting itself connected.
    {
        Scenario("open keeps failing");
        FakeHost host;
        host.connected = false;
        host.connectSucceeds = false;
        ReaSonusMidiHotplug hotplug(host, WATCHED);
        uint32_t now = 1;
        Advance(hotplug, now, 5500);
        assert(host.connects >= 5 && host.connects <= 6);
        assert(!host.connected);

        host.connectSucceeds = true;
        Advance(hotplug, now, 1100);
        assert(host.connected);
        const int connectsAfter = host.connects;
        Advance(hotplug, now, 5000);
        assert(host.connects == connectsAfter);
    }

    // GetTickCount wraps every 49 days; a surface left open across the wrap must
    // not stall or spin.
    {
        Scenario("tick count wraparound");
        FakeHost host;
        host.connected = false;
        ReaSonusMidiHotplug hotplug(host, WATCHED);
        uint32_t now = 0xffffffffu - 3000u;
        Advance(hotplug, now, 1);
        assert(host.connects == 1 && host.connected);

        host.present = false;
        host.hardwareAttached = false;
        Advance(hotplug, now, 6000); // crosses the wrap
        assert(host.disconnects == 1);

        host.hardwareAttached = true;
        hotplug.HardwareChanged(now);
        Advance(hotplug, now, 3000);
        assert(host.connects == 2 && host.connected);
    }

    // A device the user never configured (-1) is the host's business, not the
    // watchdog's: a host that reports itself satisfied is left alone.
    {
        Scenario("unconfigured device");
        FakeHost host;
        host.connected = true;
        host.present = true;
        ReaSonusMidiHotplug hotplug(host, BLIND);
        uint32_t now = 1;
        Advance(hotplug, now, 30000);
        assert(host.connects == 0 && host.disconnects == 0 && host.rescans == 0);
    }

    std::cout << "midi_hotplug_test: " << scenarios << " scenarios passed\n";
    return 0;
}
