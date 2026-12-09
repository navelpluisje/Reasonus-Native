#include "csurf_midi_watcher.hpp"

#include <atomic>

#ifdef __APPLE__

#include <CoreMIDI/CoreMIDI.h>

namespace {
    std::atomic<uint32_t> g_generation{0};
    MIDIClientRef g_client = 0;
    bool g_started = false;

    // CoreMIDI delivers this on the run loop of the thread that created the
    // client, which is REAPER's main thread, the same thread that runs the
    // surfaces. The counter is atomic regardless, since nothing documents that.
    void NotifyProc(const MIDINotification *message, void * /*refCon*/) {
        if (message != nullptr && message->messageID == kMIDIMsgSetupChanged) {
            g_generation.fetch_add(1, std::memory_order_relaxed);
        }
    }
}

void ReaSonusMidiWatcher::Start() {
    if (g_started) {
        return;
    }
    g_started = true;
    if (MIDIClientCreate(CFSTR("ReaSonus Native"), NotifyProc, nullptr, &g_client) != noErr) {
        g_client = 0;
    }
}

void ReaSonusMidiWatcher::Shutdown() {
    if (g_client != 0) {
        MIDIClientDispose(g_client);
        g_client = 0;
    }
    g_started = false;
}

bool ReaSonusMidiWatcher::Available() { return g_client != 0; }

uint32_t ReaSonusMidiWatcher::Generation() { return g_generation.load(std::memory_order_relaxed); }

#else

void ReaSonusMidiWatcher::Start() {
}

void ReaSonusMidiWatcher::Shutdown() {
}

bool ReaSonusMidiWatcher::Available() { return false; }

uint32_t ReaSonusMidiWatcher::Generation() { return 0; }

#endif
