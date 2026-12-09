#pragma once

#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <reaper_plugin.h>

// A midi_Output the surface hands to every manager once and keeps for its whole
// life. The real device sits behind it and may come and go; swapping it costs
// the managers nothing, because they only ever hold this proxy. Without it,
// reconnecting would mean rebuilding every manager, and CSurf_FP_V2_TrackManager
// deletes the shared context, navigator and output in its destructor.
//
// Every message is also remembered, so a surface that reappears can be put back
// into the state REAPER believes it is in: the controls cache what they last
// sent and skip unchanged values, so without this replay a reconnected
// FaderPort would sit with stale lights and a stale fader until each value
// happened to change on its own.
class CSurf_MidiOutProxy final : public midi_Output {
public:
    CSurf_MidiOutProxy() = default;

    ~CSurf_MidiOutProxy() override { DestroyInner(); }

    bool HasOutput() const { return inner != nullptr; }

    // Takes ownership of `out` and destroys whatever was there before.
    void SetOutput(midi_Output *out) {
        if (out == inner) {
            return;
        }
        DestroyInner();
        inner = out;
    }

    // Replays the last value of every control into the current device.
    void ReplayState() const {
        if (inner == nullptr) {
            return;
        }
        for (const auto &[key, value]: shortMessages) {
            inner->Send(
                static_cast<unsigned char>(key >> 8 & 0xff),
                static_cast<unsigned char>(key & 0xff),
                value,
                -1
            );
        }
        for (const auto &[key, bytes]: longMessages) {
            (void) key;
            ReplayLong(bytes);
        }
    }

    void BeginBlock() override {
        if (inner != nullptr) {
            inner->BeginBlock();
        }
    }

    void EndBlock(const int length, const double srate, const double curtempo) override {
        if (inner != nullptr) {
            inner->EndBlock(length, srate, curtempo);
        }
    }

    void Send(
        const unsigned char status,
        const unsigned char d1,
        const unsigned char d2,
        const int frame_offset
    ) override {
        shortMessages[static_cast<uint16_t>(status) << 8 | d1] = d2;
        if (inner != nullptr) {
            inner->Send(status, d1, d2, frame_offset);
        }
    }

    void SendMsg(MIDI_event_t *msg, const int frame_offset) override {
        if (msg != nullptr) {
            Remember(msg);
        }
        if (inner != nullptr && msg != nullptr) {
            inner->SendMsg(msg, frame_offset);
        }
    }

    void Destroy() override { delete this; }

private:
    // Longest display payload this surface family sends, plus room to spare.
    static constexpr int MAX_LONG_MESSAGE = 256;
    // A surface sends a fixed set of addresses; this only bounds the damage if a
    // future message type is keyed by its whole body.
    static constexpr size_t MAX_LONG_ENTRIES = 64;

    void DestroyInner() {
        if (inner != nullptr) {
            inner->Destroy();
            inner = nullptr;
        }
    }

    // How much of a message identifies the control it addresses, the rest being
    // the value written to it. The FaderPort display protocol is
    //   f0 00 01 06 <device> <action> <channel> ...
    // where a display write (0x12) then addresses a line and a mode write
    // (0x13) carries its payload straight away.
    static size_t AddressLength(const unsigned char *message, const int size) {
        if (size < 7 || message[0] != 0xf0) {
            return static_cast<size_t>(size);
        }
        return message[5] == 0x12 && size >= 8 ? 8 : 7;
    }

    void Remember(const MIDI_event_t *msg) {
        const int size = msg->size;
        if (size <= 0 || size > MAX_LONG_MESSAGE) {
            return;
        }
        const unsigned char *message = msg->midi_message;
        const std::string key(reinterpret_cast<const char *>(message), AddressLength(message, size));
        if (longMessages.find(key) == longMessages.end() && longMessages.size() >= MAX_LONG_ENTRIES) {
            return;
        }
        longMessages[key].assign(message, message + size);
    }

    void ReplayLong(const std::vector<unsigned char> &bytes) const {
        // Built on the stack exactly the way csurf_display.cpp builds it, so the
        // trailing bytes past midi_message[4] stay properly aligned.
        struct {
            MIDI_event_t evt;
            unsigned char tail[MAX_LONG_MESSAGE];
        } buffer{};

        const int size = static_cast<int>(bytes.size());
        buffer.evt.frame_offset = 0;
        buffer.evt.size = size;
        memcpy(buffer.evt.midi_message, bytes.data(), static_cast<size_t>(size));
        inner->SendMsg(&buffer.evt, 0);
    }

    midi_Output *inner = nullptr;
    std::map<uint16_t, unsigned char> shortMessages;
    std::map<std::string, std::vector<unsigned char> > longMessages;
};
