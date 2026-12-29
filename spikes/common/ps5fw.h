/* ps5fw.h - the console's firmware, for code bound by export offsets.
 *
 * An anchor string in a library's read-only data does not tell two firmwares
 * apart: libSceVideodec2 has "SCEVIDEODEC2" at 0x8880 on 13.60 and on 14.42,
 * with 9 of 10 functions elsewhere (GitHub issue 9: SIGILL). A table of
 * offsets is used only on the firmware it was made on.
 */
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

int sceKernelGetProsperoSystemSwVersion(void *version);
int sysctlbyname(const char *name, void *old, size_t *oldlen, const void *new_, size_t newlen);

/* BCD major and minor, 0x1360 for 13.60; 0 if the system doesn't say. */
static inline unsigned ps5fw_version(void)
{
    struct {
        uint64_t size;
        char text[0x1c];
        uint32_t version; /* 0x13600007 */
        uint8_t spare[64];
    } sw;
    memset(&sw, 0, sizeof sw);
    sw.size = offsetof(__typeof__(sw), spare);
    if (sceKernelGetProsperoSystemSwVersion(&sw) == 0 && sw.version >> 16)
        return sw.version >> 16;
    uint32_t sdk = 0;
    size_t len = sizeof sdk;
    if (sysctlbyname("kern.sdk_version", &sdk, &len, NULL, 0) == 0)
        return sdk >> 16;
    return 0;
}
