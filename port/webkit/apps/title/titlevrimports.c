/*
 * titlevrimports.c - libSceHmd2's and libSceVrTracker2's functions as ordinary
 * imports, bound by name (NID) by the system's loader on any firmware, as
 * titlevdecimports.c does for the decoder. NULL until sceSysmoduleLoadModule
 * loads the modules (0x12a, 0x12b), when View in VR is first opened.
 * psvr2.c (spikes/common/psvr2) uses these and no export offsets in the
 * browser: with one left NULL, View in VR doesn't open.
 */
#include <string.h>

#define FUNCS(X) \
    X(sceHmd2Initialize) \
    X(sceHmd2Open) \
    X(sceHmd2GetDeviceInformation) \
    X(sceHmd2GetFieldOfViewWithoutHandle) \
    X(sceHmd2ReprojectionQueryBufferSizeAlign) \
    X(sceHmd2ReprojectionQueryDisplayBufferSizeAlign) \
    X(sceHmd2ReprojectionInitialize) \
    X(sceHmd2ReprojectionEnableVrMode) \
    X(sceHmd2ReprojectionDisableVrMode) \
    X(sceHmd2ReprojectionBeginFrame) \
    X(sceHmd2ReprojectionGetPredictedDisplayTime) \
    X(sceHmd2ReprojectionSetParam) \
    X(sceHmd2ReprojectionSetRenderConfig) \
    X(sceHmd2ReprojectionTerminate) \
    X(sceHmd2Close) \
    X(sceHmd2Terminate) \
    X(sceVrTracker2QueryMemory) \
    X(sceVrTracker2Initialize) \
    X(sceVrTracker2RegisterDevice) \
    X(sceVrTracker2GetResult) \
    X(sceVrTracker2UnregisterDevice) \
    X(sceVrTracker2Finalize)

#define DECLARE(name) extern void name(void);
FUNCS(DECLARE)

void* psvr2_import(const char* name);
__attribute__((noinline)) void* psvr2_import(const char* name)
{
#define MATCH(function)          \
    if (!strcmp(name, #function)) \
        return (void*)function;
    FUNCS(MATCH)
    return NULL;
}
