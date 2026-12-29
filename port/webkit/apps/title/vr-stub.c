/*
 * Link-only stubs: the libSceHmd2.sprx (-DVR_STUB_HMD2) or libSceVrTracker2.sprx
 * functions View in VR uses, which the payload SDK's stubs lack. package.sh
 * links against them so the converter writes system imports (as
 * videodec2-stub.c); these bodies are never in the title.
 */
#define STUB(name) int name(void) { return 0; }
#ifdef VR_STUB_HMD2
STUB(sceHmd2Initialize)
STUB(sceHmd2Open)
STUB(sceHmd2GetDeviceInformation)
STUB(sceHmd2GetFieldOfViewWithoutHandle)
STUB(sceHmd2ReprojectionQueryBufferSizeAlign)
STUB(sceHmd2ReprojectionQueryDisplayBufferSizeAlign)
STUB(sceHmd2ReprojectionInitialize)
STUB(sceHmd2ReprojectionEnableVrMode)
STUB(sceHmd2ReprojectionDisableVrMode)
STUB(sceHmd2ReprojectionBeginFrame)
STUB(sceHmd2ReprojectionGetPredictedDisplayTime)
STUB(sceHmd2ReprojectionSetParam)
STUB(sceHmd2ReprojectionSetRenderConfig)
STUB(sceHmd2ReprojectionTerminate)
STUB(sceHmd2Close)
STUB(sceHmd2Terminate)
#else
STUB(sceVrTracker2QueryMemory)
STUB(sceVrTracker2Initialize)
STUB(sceVrTracker2RegisterDevice)
STUB(sceVrTracker2GetResult)
STUB(sceVrTracker2UnregisterDevice)
STUB(sceVrTracker2Finalize)
#endif
