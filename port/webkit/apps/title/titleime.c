/*
 * titleime.c - load the system keyboard (libSceImeDialog) into the browser
 * title and bind its functions.
 *
 * The keyboard is an ordinary import, as in ProsperoStore: eboot.bin imports
 * sceImeDialog* (the SDK's stub) and sceCommonDialogInitialize (a link-only
 * stub, commondialog-stub.c). The system doesn't load libSceImeDialog when
 * the title starts, so those imports are NULL until
 * sceSysmoduleLoadModule(0x96) loads it; then the loader binds them by NID,
 * on any firmware (13.60, 2026-11-18: Init went from 0 to base + 0xc00, the
 * keyboard opened, typed, and did passwords and the address bar).
 * libSceCommonDialog is bound at start.
 *
 * There is no other way in: 0.1.0 to 0.2.1 bound 13.60 export offsets (no
 * keyboard on other firmware, GitHub issue 1), then those were a fallback,
 * checked by an anchor string only, which doesn't tell firmwares apart
 * (ps5fw.h, issue 9). With an import left NULL there is no system keyboard.
 *
 * Title only (package.sh); WPEDisplayPS5 calls ps5wk_title_load_ime() when
 * it is linked in (a weak reference, NULL in payloads).
 */
#define SPIKE_NAME "ps5browser"
#include "common/spike.h"

#include <stdint.h>
#include <string.h>

int sceSysmoduleLoadModule(uint32_t id);

/* Same layout as PS5Sce.h's PS5ImeFunctions. */
struct ps5wk_ime_functions {
    int (*init)(const void* param, const void* extended);
    int (*get_status)(void);
    int (*get_result)(void* result);
    int (*term)(void);
    int (*abort)(void);
    int (*common_dialog_initialize)(void);
    int (*get_panel_size)(const void* param, uint32_t* width, uint32_t* height);
};

#define SYSMODULE_IME_DIALOG 0x96

extern int sceImeDialogInit(const void*, const void*);
extern int sceImeDialogGetStatus(void);
extern int sceImeDialogGetResult(void*);
extern int sceImeDialogTerm(void);
extern int sceImeDialogAbort(void);
extern int sceImeDialogGetPanelSize(const void*, uint32_t*, uint32_t*);
extern int sceCommonDialogInitialize(void);

/* The imports' addresses as they are now. Not inlined: the compiler takes
 * import addresses (GOT loads) as constant and could read them before the
 * module is loaded. */
__attribute__((noinline)) static void read_imports(struct ps5wk_ime_functions* out)
{
    out->init = sceImeDialogInit;
    out->get_status = sceImeDialogGetStatus;
    out->get_result = sceImeDialogGetResult;
    out->term = sceImeDialogTerm;
    out->abort = sceImeDialogAbort;
    out->get_panel_size = sceImeDialogGetPanelSize;
    out->common_dialog_initialize = sceCommonDialogInitialize;
}

/* Loads the module and reads the imports. Returns 0 when init, get_status,
 * get_result and term are all bound; else nothing is (no system keyboard). */
int ps5wk_title_load_ime(struct ps5wk_ime_functions* out)
{
    int rc = sceSysmoduleLoadModule(SYSMODULE_IME_DIALOG);
    read_imports(out);
    const int ok = out->init && out->get_status && out->get_result && out->term;
    spike_log("ime: sysmodule 0x96 -> 0x%08x; imports %s (Init %p, CommonDialogInitialize %p)", (unsigned)rc,
        ok ? "bound" : "not bound: no system keyboard", (void*)out->init, (void*)out->common_dialog_initialize);
    if (!ok)
        memset(out, 0, sizeof *out);
    return ok ? 0 : -1;
}
