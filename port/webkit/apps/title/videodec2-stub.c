/*
 * Link-only stub: the libSceVideodec2.sprx functions the title uses, which
 * the payload SDK's stubs lack. package.sh links against it so the converter
 * writes system imports (as commondialog-stub.c); these bodies are never in
 * the title.
 */
#define STUB(name) int name(void) { return 0; }
STUB(sceVideodec2QueryComputeMemoryInfo)
STUB(sceVideodec2AllocateComputeQueue)
STUB(sceVideodec2ReleaseComputeQueue)
STUB(sceVideodec2QueryDecoderMemoryInfo)
STUB(sceVideodec2CreateDecoder)
STUB(sceVideodec2DeleteDecoder)
STUB(sceVideodec2Reset)
STUB(sceVideodec2Decode)
STUB(sceVideodec2Flush)
STUB(sceVideodec2GetPictureInfo)
