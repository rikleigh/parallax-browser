/*
 * titlevdecimports.c - libSceVideodec2's functions as ordinary imports, bound
 * by name (NID) by the system's loader on any firmware, as titleime.c does
 * for the keyboard. NULL until sceSysmoduleLoadModule(0xCF) loads the module.
 * vdec2_load() (spikes/09-hw-decode/vdec2.c) uses these and no export offsets
 * in the browser: with one left NULL, video is decoded in software.
 *
 * A file of its own: vdec2.c has pointers with the functions' names. Each
 * address is read in code when asked for (a GOT load), not from a static
 * table, which the loader fills only once, before the module is there.
 */
#include <string.h>

#define FUNCS(X)                          \
    X(sceVideodec2QueryComputeMemoryInfo) \
    X(sceVideodec2AllocateComputeQueue)   \
    X(sceVideodec2ReleaseComputeQueue)    \
    X(sceVideodec2QueryDecoderMemoryInfo) \
    X(sceVideodec2CreateDecoder)          \
    X(sceVideodec2DeleteDecoder)          \
    X(sceVideodec2Reset)                  \
    X(sceVideodec2Decode)                 \
    X(sceVideodec2Flush)                  \
    X(sceVideodec2GetPictureInfo)

#define DECLARE(name) extern void name(void);
FUNCS(DECLARE)

void* vdec2_import(const char* name);
__attribute__((noinline)) void* vdec2_import(const char* name)
{
#define MATCH(function)          \
    if (!strcmp(name, #function)) \
        return (void*)function;
    FUNCS(MATCH)
    return NULL;
}
