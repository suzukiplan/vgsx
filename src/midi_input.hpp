#pragma once
#include <cstddef>
#include <cstdint>
#include <mutex>

class MidiInput
{
  public:
    void setConnected(bool available)
    {
        std::lock_guard<std::mutex> lock(mutex);
        connected = available;
        head = count = 0;
        status = pending = 0;
    }

    bool isConnected()
    {
        std::lock_guard<std::mutex> lock(mutex);
        return connected;
    }

    void clear()
    {
        std::lock_guard<std::mutex> lock(mutex);
        head = count = 0;
    }

    uint32_t read()
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (!count) return 0;
        uint32_t event = queue[head];
        head = (head + 1) % capacity;
        --count;
        return event;
    }

    void receive(const uint8_t* bytes, std::size_t length)
    {
        std::lock_guard<std::mutex> lock(mutex);
        if (!connected) return;
        for (std::size_t i = 0; i < length; ++i) {
            uint8_t b = bytes[i];
            // Real-time messages may appear even between two data bytes.
            if (b >= 0xF8) continue;
            if (b & 0x80) {
                status = b < 0xF0 ? b : 0;
                pending = 0;
                continue;
            }
            if (!status) continue;
            unsigned kind = status >> 4;
            if (!pending && kind != 12 && kind != 13) {
                first = b;
                pending = 1;
                continue;
            }
            uint32_t type, payload;
            switch (kind) {
                case 8: case 9:
                    type = kind == 9 && b ? 1 : 0;
                    payload = (b << 8) | first;
                    break;
                case 10: type = 6; payload = (b << 8) | first; break;
                case 11: type = 2; payload = (first << 8) | b; break;
                case 12: type = 4; payload = b; break;
                case 13: type = 5; payload = b; break;
                default: type = 3; payload = uint16_t(((b << 7) | first) - 8192); break;
            }
            pending = 0;
            if (count == capacity) {
                head = count = 0;
                for (unsigned ch = 0; ch < 16; ++ch)
                    queue[count++] = 0xA0007800u | (ch << 24);
            }
            queue[(head + count) % capacity] =
                0x80000000u | (type << 28) | (uint32_t(status & 15) << 24) | payload;
            ++count;
        }
    }

  private:
    static constexpr unsigned capacity = 2048;
    std::mutex mutex;
    uint32_t queue[capacity];
    unsigned head = 0, count = 0;
    uint8_t status = 0, pending = 0, first = 0;
    bool connected = false;
};
