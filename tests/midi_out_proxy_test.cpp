#include "../src/shared/csurf_midi_out_proxy.hpp"
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

// Stands in for a FaderPort: records what actually reached the wire.
struct FakeDevice final : midi_Output {
    std::vector<std::string> shortMsgs;
    std::vector<std::string> longMsgs;
    bool *destroyed;

    explicit FakeDevice(bool *flag) : destroyed(flag) {
    }

    void Send(const unsigned char status, const unsigned char d1, const unsigned char d2, int) override {
        char buffer[32];
        snprintf(buffer, sizeof(buffer), "%02x %02x %02x", status, d1, d2);
        shortMsgs.emplace_back(buffer);
    }

    void SendMsg(MIDI_event_t *msg, int) override {
        std::string hex;
        char buffer[8];
        for (int i = 0; i < msg->size; ++i) {
            snprintf(buffer, sizeof(buffer), "%s%02x", i ? " " : "", msg->midi_message[i]);
            hex += buffer;
        }
        longMsgs.push_back(hex);
    }

    void Destroy() override {
        if (destroyed != nullptr) {
            *destroyed = true;
        }
        delete this;
    }
};

namespace {
    // Builds a display write the way csurf_display.cpp does.
    void SendDisplay(
        midi_Output *out,
        const unsigned char device,
        const unsigned char action,
        const unsigned char channel,
        const unsigned char line,
        const char *text
    ) {
        struct {
            MIDI_event_t evt;
            unsigned char tail[256];
        } data{};

        data.evt.frame_offset = 0;
        data.evt.size = 0;
        data.evt.midi_message[data.evt.size++] = 0xf0;
        data.evt.midi_message[data.evt.size++] = 0x00;
        data.evt.midi_message[data.evt.size++] = 0x01;
        data.evt.midi_message[data.evt.size++] = 0x06;
        data.evt.midi_message[data.evt.size++] = device;
        data.evt.midi_message[data.evt.size++] = action;
        data.evt.midi_message[data.evt.size++] = channel;
        if (action == 0x12) {
            data.evt.midi_message[data.evt.size++] = line;
            data.evt.midi_message[data.evt.size++] = 0x00; // alignment
        } else {
            data.evt.midi_message[data.evt.size++] = line; // mode payload
        }
        for (const char *p = text; *p != 0; ++p) {
            data.evt.midi_message[data.evt.size++] = static_cast<unsigned char>(*p);
        }
        data.evt.midi_message[data.evt.size++] = 0xf7;

        out->SendMsg(&data.evt, 0);
    }

    int checks = 0;

    void Check(const bool condition, const char *what) {
        if (!condition) {
            std::cerr << "FAILED: " << what << "\n";
            abort();
        }
        ++checks;
    }
}

int main() {
    // Messages sent while no device is attached are remembered, not lost.
    {
        auto *proxy = new CSurf_MidiOutProxy();
        Check(!proxy->HasOutput(), "starts with no device");
        proxy->Send(0x90, 0x20, 0x7f, -1); // a lit button
        proxy->Send(0xe0, 0x00, 0x40, -1); // fader position
        proxy->ReplayState(); // must be a no-op, not a crash

        bool destroyed = false;
        auto *device = new FakeDevice(&destroyed);
        proxy->SetOutput(device);
        Check(proxy->HasOutput(), "device attached");
        Check(device->shortMsgs.empty(), "attaching sends nothing by itself");

        proxy->ReplayState();
        Check(device->shortMsgs.size() == 2, "both controls replayed");
        Check(device->shortMsgs[0] == "90 20 7f", "button replayed");
        Check(device->shortMsgs[1] == "e0 00 40", "fader replayed");

        proxy->Destroy();
        Check(destroyed, "proxy destroys the device behind it");
    }

    // Only the latest value of a control is replayed, and each control once.
    {
        auto *proxy = new CSurf_MidiOutProxy();
        for (int i = 0; i < 100; ++i) {
            proxy->Send(0x90, 0x20, static_cast<unsigned char>(i & 0x7f), -1);
        }
        proxy->Send(0x90, 0x21, 0x01, -1);

        auto *device = new FakeDevice(nullptr);
        proxy->SetOutput(device);
        proxy->ReplayState();
        Check(device->shortMsgs.size() == 2, "one message per control");
        Check(device->shortMsgs[0] == "90 20 63", "latest value kept");
        Check(device->shortMsgs[1] == "90 21 01", "second control kept");
        proxy->Destroy();
    }

    // Swapping devices hands the full state to the new one and releases the old.
    {
        auto *proxy = new CSurf_MidiOutProxy();
        bool firstDestroyed = false;
        proxy->SetOutput(new FakeDevice(&firstDestroyed));
        proxy->Send(0x90, 0x05, 0x7f, -1);

        auto *second = new FakeDevice(nullptr);
        proxy->SetOutput(second);
        Check(firstDestroyed, "old device released on swap");
        proxy->ReplayState();
        Check(second->shortMsgs.size() == 1 && second->shortMsgs[0] == "90 05 7f", "state moved across");
        proxy->Destroy();
    }

    // Display writes are keyed per line, mode writes per channel, so a
    // reconnected FP8 gets every line back exactly once.
    {
        auto *proxy = new CSurf_MidiOutProxy();
        SendDisplay(proxy, 0x14, 0x12, 0x00, 0x00, "Kick");
        SendDisplay(proxy, 0x14, 0x12, 0x00, 0x01, "-6.0");
        SendDisplay(proxy, 0x14, 0x12, 0x00, 0x00, "Snare"); // overwrites line 0
        SendDisplay(proxy, 0x14, 0x12, 0x01, 0x00, "Bass"); // other channel
        SendDisplay(proxy, 0x14, 0x13, 0x00, 0x03, ""); // display mode
        SendDisplay(proxy, 0x14, 0x13, 0x00, 0x02, ""); // mode changed again

        auto *device = new FakeDevice(nullptr);
        proxy->SetOutput(device);
        proxy->ReplayState();

        Check(device->longMsgs.size() == 4, "four distinct addresses");
        int snare = 0, kick = 0, modes = 0;
        for (const auto &message: device->longMsgs) {
            if (message.find("53 6e 61 72 65") != std::string::npos) ++snare; // "Snare"
            if (message.find("4b 69 63 6b") != std::string::npos) ++kick; // "Kick"
            if (message.rfind("f0 00 01 06 14 13", 0) == 0) ++modes;
        }
        Check(snare == 1, "line 0 shows the newest text");
        Check(kick == 0, "superseded text is not replayed");
        Check(modes == 1, "one mode write per channel");
        Check(device->longMsgs.back() == "f0 00 01 06 14 13 00 02 f7", "newest mode kept");
        proxy->Destroy();
    }

    // Live traffic still reaches the device, and detaching is safe.
    {
        auto *proxy = new CSurf_MidiOutProxy();
        auto *device = new FakeDevice(nullptr);
        proxy->SetOutput(device);
        proxy->Send(0x90, 0x01, 0x7f, -1);
        Check(device->shortMsgs.size() == 1, "passes through while attached");

        proxy->SetOutput(nullptr);
        Check(!proxy->HasOutput(), "detached");
        proxy->Send(0x90, 0x02, 0x7f, -1); // must not crash or reach anything
        proxy->SendMsg(nullptr, 0); // defensive: a null event is ignored

        auto *replacement = new FakeDevice(nullptr);
        proxy->SetOutput(replacement);
        proxy->ReplayState();
        Check(replacement->shortMsgs.size() == 2, "traffic during the gap is kept");
        proxy->Destroy();
    }

    std::cout << "midi_out_proxy_test: " << checks << " checks passed\n";
    return 0;
}
