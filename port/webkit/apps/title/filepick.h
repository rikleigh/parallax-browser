/*
 * A page's file input (<input type="file">): WebKit's run-file-chooser
 * request, answered from the menu's Files list (files.c's file mode). See
 * port/webkit/README.md ("File inputs").
 *
 * One request at a time (WebKit has one open panel per page). It is always
 * finished: with the files chosen, or cancelled when the menu closes, another
 * tab is shown, its page goes to another address, its view goes or its
 * WebProcess ends; else the page's input would wait for ever.
 *
 * Main thread.
 */
#pragma once

#include <glib.h>
#include <wpe/webkit.h>

/* ps5browser.c: every tab's view (ps5wk_connect_web_view). */
void ps5wk_filepick_connect(WebKitWebView* view);

/* A request is waiting for files. */
gboolean ps5wk_filepick_pending(void);
/* The page lets several files be chosen (multiple). */
gboolean ps5wk_filepick_multiple(void);
/* The site that asked ("example.com"; "the page" when it has no host). */
const char* ps5wk_filepick_site(void);
/* Whether a file of this name is of a type the input's accept asks for
 * (TRUE when it asks for none, or only for extensions: WPE gives the MIME
 * types alone). Anything can still be chosen: this only marks the rows. */
gboolean ps5wk_filepick_accepts(const char* name);
/* What accept asks for, for people ("Images", "image/png, PDF"); NULL: anything. */
const char* ps5wk_filepick_accept_text(void);

/* files.c: these files (absolute paths) are the answer. */
void ps5wk_filepick_select(const char* const* paths);
/* files.c and the hooks below: no files (why, for the log). */
void ps5wk_filepick_cancel(const char* why);

/* browserui.c: the menu closed. */
void ps5wk_filepick_menu_closed(void);
/* ps5browser.c: another view is the shown one (a tab switch or close). */
void ps5wk_filepick_view_shown(WebKitWebView* view);

/* /browser/state: "filePick":{...} (appended to out). */
void ps5wk_filepick_json(GString* out);
