/* The level an HEVC stream states, raised in its parameter sets.
 *
 * Videodec2 (13.60) decodes pictures taller than 2176 lines or wider than
 * 4096 only when the stream says level 6 or more: 5.x (legal, and what
 * encoders write for 2048x4096 or 5120x1440) fails every decode call
 * (0x811d0111). The level only states limits, nothing is decoded by it, so
 * the copy sent to the decoder says 6.1. */
#ifndef PS5_HEVCLEVEL_H
#define PS5_HEVCLEVEL_H
#include <stddef.h>
#include <stdint.h>

#define HEVC_LEVEL_6_1 183 /* general_level_idc: level x 30 */

/* One NAL unit (header first, emulation prevention bytes in): 1 if it is a
 * VPS or SPS whose level was raised. Same length: neither value is <= 3, so
 * the emulation prevention stays right. */
static inline int hevc_nal_raise_level(uint8_t *nal, size_t len)
{
    if (len < 2)
        return 0;
    unsigned type = (nal[0] >> 1) & 0x3f;
    /* general_level_idc in the unescaped NAL: after the header (2), the VPS's
     * 4 or the SPS's 1 byte, and 11 of profile_tier_level. */
    size_t want = type == 32 ? 17 : type == 33 ? 14 : 0, at = 0;
    unsigned zeros = 0;
    if (!want)
        return 0;
    for (size_t i = 0; i < len; i++) {
        if (zeros >= 2 && nal[i] == 3) {
            zeros = 0;
            continue;
        }
        if (at++ == want) {
            if (nal[i] <= 3 || nal[i] >= 180)
                return 0;
            nal[i] = HEVC_LEVEL_6_1;
            return 1;
        }
        zeros = nal[i] ? 0 : zeros + 1;
    }
    return 0;
}

/* An Annex-B access unit: the parameter sets before its first slice. */
static inline int hevc_au_raise_level(uint8_t *au, size_t size)
{
    int raised = 0;
    for (size_t i = 0; i + 5 <= size; i++) {
        if (au[i] || au[i + 1] || au[i + 2] != 1)
            continue;
        i += 3;
        if (((au[i] >> 1) & 0x3f) < 32)
            break;
        raised += hevc_nal_raise_level(au + i, size - i);
    }
    return raised;
}
#endif
