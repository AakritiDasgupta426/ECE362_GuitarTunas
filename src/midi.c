#include "logic.h"
#include <string.h>
static bool variable(const uint8_t *data, size_t end, size_t *position, uint32_t *value) {
    *value = 0;
    for (unsigned index = 0; index < 4 && *position < end; ++index) {
        uint8_t byte = data[(*position)++];
        *value = (*value << 7) | (byte & 127);
        if (!(byte & 128)) return true;
    }
    return false;
}
bool midi_targets(const uint8_t *data, size_t length, uint8_t notes[6]) {
    if (!data || !notes || length < 22 || memcmp(data, "MThd\0\0\0\6\0\0\0\1", 12) ||
        (data[12] & 128) || !(data[12] | data[13]) || memcmp(data + 14, "MTrk", 4)) return false;
    uint32_t track = ((uint32_t)data[18] << 24) | ((uint32_t)data[19] << 16) | ((uint32_t)data[20] << 8) | data[21];
    if (track != length - 22) return false;
    size_t position = 22;
    unsigned found = 0;
    uint8_t running = 0, temporary[6];
    while (position < length) {
        uint32_t delta, size;
        if (!variable(data, length, &position, &delta) || position == length) return false;
        uint8_t status = data[position];
        if (status & 128) ++position;
        else if (running) status = running;
        else return false;
        if (status == 255) {
            running = 0;
            if (position == length) return false;
            uint8_t type = data[position++];
            if (!variable(data, length, &position, &size) || size > length - position) return false;
            if (type == 47) {
                if (size || position != length || found != 6) return false;
                memcpy(notes, temporary, 6);
                return true;
            }
            position += size;
        } else if (status == 240 || status == 247) {
            running = 0;
            if (!variable(data, length, &position, &size) || size > length - position) return false;
            position += size;
        } else if (status >= 128 && status < 240) {
            running = status;
            unsigned bytes = (status >> 4 == 12 || status >> 4 == 13) ? 1 : 2;
            if (length - position < bytes) return false;
            for (unsigned index = 0; index < bytes; ++index) if (data[position + index] & 128) return false;
            if ((status & 240) == 144 && data[position + 1]) {
                if (found == 6 || data[position] < 36 || data[position] > 76) return false;
                temporary[found++] = data[position];
            }
            position += bytes;
        } else return false;
    }
    return false;
}
