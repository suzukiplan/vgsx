#pragma once
#include "midi_input.hpp"
#include <chrono>

#if defined(__APPLE__)
#include <CoreMIDI/CoreMIDI.h>
#elif defined(__linux__)
#include <cerrno>
#include <fcntl.h>
#include <glob.h>
#include <unistd.h>
#endif

class MidiHost
{
  public:
    explicit MidiHost(MidiInput& input) : input(input) {}

    ~MidiHost()
    {
#if defined(__APPLE__)
        if (client) MIDIClientDispose(client);
#elif defined(__linux__)
        if (fd >= 0) close(fd);
#endif
        input.setConnected(false);
    }

    void poll()
    {
        auto now = std::chrono::steady_clock::now();
        if (now >= nextScan) {
            nextScan = now + std::chrono::milliseconds(250);
            scan();
        }
#if defined(__linux__)
        if (fd < 0) return;
        uint8_t bytes[1024];
        // Bound host work per frame even when a device streams continuously.
        for (int i = 0; i < 16; ++i) {
            ssize_t n = read(fd, bytes, sizeof(bytes));
            if (n > 0) {
                input.receive(bytes, n);
                continue;
            }
            if (n < 0 && (errno == EAGAIN || errno == EINTR)) break;
            close(fd);
            fd = -1;
            input.setConnected(false);
            break;
        }
#endif
    }

  private:
    MidiInput& input;
    std::chrono::steady_clock::time_point nextScan{};

#if defined(__APPLE__)
    MIDIClientRef client = 0;
    MIDIPortRef port = 0;
    MIDIEndpointRef source = 0;
    std::mutex sourceMutex;
    uintptr_t generation = 0;

    static void receive(const MIDIPacketList* list, void* context, void* token)
    {
        auto& host = *static_cast<MidiHost*>(context);
        std::lock_guard<std::mutex> lock(host.sourceMutex);
        if (reinterpret_cast<uintptr_t>(token) != host.generation) return;
        const MIDIPacket* packet = list->packet;
        for (UInt32 i = 0; i < list->numPackets; ++i) {
            host.input.receive(packet->data, packet->length);
            packet = MIDIPacketNext(packet);
        }
    }

    static bool available(MIDIEndpointRef endpoint)
    {
        MIDIEntityRef entity = 0;
        SInt32 offline = 0;
        return endpoint && MIDIEndpointGetEntity(endpoint, &entity) == noErr && entity &&
               (MIDIObjectGetIntegerProperty(endpoint, kMIDIPropertyOffline, &offline) != noErr || !offline);
    }

    void scan()
    {
        if (!client && MIDIClientCreate(CFSTR("VGS-X"), nullptr, nullptr, &client) != noErr) return;
        if (!port && MIDIInputPortCreate(client, CFSTR("Keyboard"), receive, this, &port) != noErr) return;
        if (source && available(source)) return;
        if (source) {
            MIDIPortDisconnectSource(port, source);
            std::lock_guard<std::mutex> lock(sourceMutex);
            ++generation;
            source = 0;
            input.setConnected(false);
        }
        for (ItemCount i = 0; i < MIDIGetNumberOfSources(); ++i) {
            auto endpoint = MIDIGetSource(i);
            if (!available(endpoint)) continue;
            std::lock_guard<std::mutex> lock(sourceMutex);
            if (MIDIPortConnectSource(port, endpoint, reinterpret_cast<void*>(++generation)) == noErr) {
                source = endpoint;
                input.setConnected(true);
                break;
            }
        }
    }
#elif defined(__linux__)
    int fd = -1;
    void scan()
    {
        if (fd >= 0) return;
        glob_t devices{};
        if (glob("/dev/snd/midiC*D*", 0, nullptr, &devices) == 0) {
            for (size_t i = 0; i < devices.gl_pathc; ++i) {
                fd = open(devices.gl_pathv[i], O_RDONLY | O_NONBLOCK | O_CLOEXEC);
                if (fd >= 0) {
                    input.setConnected(true);
                    break;
                }
            }
        }
        globfree(&devices);
    }
#else
    void scan() {}
#endif
};
