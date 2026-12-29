/* 14.42 export offsets, reported and tried on a 14.42 console by
 * TheHuskinator (GitHub issue 9); not checked against the library here.
 * The anchor is the same as 13.60's: only the firmware tells them apart. */
static const export_sig_t klibSceVideodec2Exports_1442[] = {
  {"sceVideodec2QueryComputeMemoryInfo", 0x550},
  {"sceVideodec2AllocateComputeQueue", 0x650},
  {"sceVideodec2ReleaseComputeQueue", 0x960},
  {"sceVideodec2QueryDecoderMemoryInfo", 0xa00},
  {"sceVideodec2CreateDecoder", 0xb90},
  {"sceVideodec2DeleteDecoder", 0x3310},
  {"sceVideodec2Reset", 0x31e0},
  {"sceVideodec2Decode", 0x1280},
  {"sceVideodec2Flush", 0x1be0},
  {"sceVideodec2GetPictureInfo", 0x2110},
};
static const export_anchor_t klibSceVideodec2Anchor_1442 = {0x8880, "SCEVIDEODEC2"};
