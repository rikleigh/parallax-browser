/*
 * A page's file input: see filepick.h.
 *
 * WebKit sends runOpenPanel to the UI process (here, the title) and the
 * view emits run-file-chooser. WPE's own handler does nothing (it returns
 * FALSE) and the request is cancelled when it goes, so the input did
 * nothing. Here the request is kept and the menu opens on Files in its file
 * mode (files.c): X on a file chooses it (with multiple, marks it, and the
 * top row "Choose these N files" sends them). webkit_file_chooser_request_select_files
 * then adds the paths to the NetworkProcess's allow-list, which reads the
 * bytes for the form's POST or a FileReader.
 */
#define SPIKE_NAME "ps5browser"
#include "common/spike.h"
#include "filepick.h"
#include "browser.h"
#include "downloads.h"
#include "files.h"
#include "profile.h"

#include <string.h>

static struct {
    WebKitFileChooserRequest* request; /* a ref; NULL: none waiting */
    WebKitWebView* view;               /* weak (viewGone) */
    gboolean multiple;
    char* site;
    char** accept;       /* the MIME types asked for, lower case (NULL: any) */
    char acceptText[64]; /* "" any */
} pending;

static char* lastFolder; /* the folder the last file was chosen from (this run) */

/* ---------------------------------------------------------------- types */

/* What Files lists, by extension: enough for accept="image/..." and the
 * like. Unknown extensions match only an accept of nothing. */
static const struct {
    const char* ext;
    const char* type;
} kTypes[] = {
    { "jpg", "image/jpeg" }, { "jpeg", "image/jpeg" }, { "jfif", "image/jpeg" }, { "png", "image/png" }, { "gif", "image/gif" },
    { "webp", "image/webp" }, { "avif", "image/avif" }, { "heic", "image/heic" }, { "heif", "image/heif" }, { "bmp", "image/bmp" },
    { "svg", "image/svg+xml" }, { "ico", "image/x-icon" }, { "tif", "image/tiff" }, { "tiff", "image/tiff" }, { "jxl", "image/jxl" },
    { "mp4", "video/mp4" }, { "m4v", "video/mp4" }, { "mov", "video/quicktime" }, { "webm", "video/webm" }, { "mkv", "video/x-matroska" },
    { "avi", "video/x-msvideo" }, { "ts", "video/mp2t" }, { "mpg", "video/mpeg" }, { "mpeg", "video/mpeg" },
    { "mp3", "audio/mpeg" }, { "m4a", "audio/mp4" }, { "aac", "audio/aac" }, { "wav", "audio/wav" }, { "ogg", "audio/ogg" },
    { "oga", "audio/ogg" }, { "opus", "audio/opus" }, { "flac", "audio/flac" },
    { "txt", "text/plain" }, { "log", "text/plain" }, { "md", "text/markdown" }, { "csv", "text/csv" }, { "html", "text/html" },
    { "htm", "text/html" }, { "css", "text/css" }, { "js", "text/javascript" }, { "xml", "text/xml" },
    { "json", "application/json" }, { "pdf", "application/pdf" }, { "zip", "application/zip" }, { "7z", "application/x-7z-compressed" },
    { "rar", "application/vnd.rar" }, { "gz", "application/gzip" }, { "tar", "application/x-tar" },
    { "doc", "application/msword" }, { "docx", "application/vnd.openxmlformats-officedocument.wordprocessingml.document" },
    { "xls", "application/vnd.ms-excel" }, { "xlsx", "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet" },
    { "ppt", "application/vnd.ms-powerpoint" }, { "pptx", "application/vnd.openxmlformats-officedocument.presentationml.presentation" },
    { "odt", "application/vnd.oasis.opendocument.text" }, { "epub", "application/epub+zip" },
    { "ttf", "font/ttf" }, { "otf", "font/otf" }, { "woff", "font/woff" }, { "woff2", "font/woff2" },
};

static const char* typeOf(const char* name)
{
    const char* dot = name ? strrchr(name, '.') : NULL;
    if (!dot || dot == name || !dot[1])
        return NULL;
    for (unsigned i = 0; i < G_N_ELEMENTS(kTypes); i++) {
        if (!g_ascii_strcasecmp(dot + 1, kTypes[i].ext))
            return kTypes[i].type;
    }
    return NULL;
}

gboolean ps5wk_filepick_accepts(const char* name)
{
    if (!pending.accept || !pending.accept[0])
        return TRUE;
    const char* type = typeOf(name);
    for (char** a = pending.accept; *a; a++) {
        if (!strcmp(*a, "*/*") || !strcmp(*a, "*"))
            return TRUE;
        if (!type)
            continue;
        size_t len = strlen(*a);
        gboolean wild = len >= 2 && !strcmp(*a + len - 2, "/*");
        if (wild ? !strncmp(type, *a, len - 1) : !strcmp(type, *a))
            return TRUE;
    }
    return FALSE;
}

static void describeAccept(void)
{
    GString* text = g_string_new(NULL);
    for (char** a = pending.accept; a && *a; a++) {
        const char* word = !strcmp(*a, "image/*") ? "Images"
            : !strcmp(*a, "video/*")              ? "Videos"
            : !strcmp(*a, "audio/*")              ? "Sound"
            : !strcmp(*a, "text/*")               ? "Text"
            : !strcmp(*a, "application/pdf")      ? "PDF"
                                                  : *a;
        if (strstr(text->str, word))
            continue; /* image/heic and image/heif, added by WebKit for image types */
        g_string_append_printf(text, "%s%s", text->len ? ", " : "", word);
    }
    snprintf(pending.acceptText, sizeof pending.acceptText, "%s", text->str);
    g_string_free(text, TRUE);
}

/* ---------------------------------------------------------------- the request */

gboolean ps5wk_filepick_pending(void)
{
    return pending.request != NULL;
}

gboolean ps5wk_filepick_multiple(void)
{
    return pending.multiple;
}

const char* ps5wk_filepick_site(void)
{
    return pending.site ? pending.site : "the page";
}

const char* ps5wk_filepick_accept_text(void)
{
    return pending.request && pending.acceptText[0] ? pending.acceptText : NULL;
}

static void viewGone(gpointer data, GObject* gone);
static void onLoadChanged(WebKitWebView* view, WebKitLoadEvent event, gpointer data);
static void onTerminated(WebKitWebView* view, WebKitWebProcessTerminationReason reason, gpointer data);

/* The request answered (paths: chosen, NULL: cancelled) and let go; Files
 * leaves its file mode. */
static void finish(const char* const* paths, const char* why)
{
    WebKitFileChooserRequest* request = pending.request;
    WebKitWebView* view = pending.view;
    if (!request) {
        ps5wk_files_pick_file_end(); /* nothing waits: no file mode either */
        return;
    }
    pending.request = NULL;
    pending.view = NULL;
    if (view) {
        g_signal_handlers_disconnect_matched(view, G_SIGNAL_MATCH_DATA, 0, 0, NULL, NULL, &pending);
        g_object_weak_unref(G_OBJECT(view), viewGone, NULL);
    }
    if (paths) {
        /* WebKit decodes %-escapes in the paths it is given: a '%' in a
         * name is sent as "%25". */
        guint n = g_strv_length((char**)paths);
        char** escaped = g_new0(char*, n + 1);
        for (guint i = 0; i < n; i++) {
            char** parts = g_strsplit(paths[i], "%", -1);
            escaped[i] = g_strjoinv("%25", parts);
            g_strfreev(parts);
        }
        webkit_file_chooser_request_select_files(request, (const char* const*)escaped);
        g_strfreev(escaped);
        spike_log("[filepick] %u file%s chosen", n, n == 1 ? "" : "s");
    } else {
        webkit_file_chooser_request_cancel(request);
        spike_log("[filepick] cancelled (%s)", why ? why : "?");
    }
    g_object_unref(request);
    g_clear_pointer(&pending.site, g_free);
    g_clear_pointer(&pending.accept, g_strfreev);
    pending.acceptText[0] = 0;
    pending.multiple = FALSE;
    ps5wk_files_pick_file_end();
}

void ps5wk_filepick_select(const char* const* paths)
{
    if (!pending.request || !paths || !paths[0]) {
        ps5wk_filepick_cancel("no files");
        return;
    }
    g_free(lastFolder);
    lastFolder = g_path_get_dirname(paths[0]);
    finish(paths, NULL);
}

void ps5wk_filepick_cancel(const char* why)
{
    finish(NULL, why);
}

void ps5wk_filepick_menu_closed(void)
{
    finish(NULL, "the menu closed");
}

void ps5wk_filepick_view_shown(WebKitWebView* view)
{
    if (pending.request && view != pending.view)
        finish(NULL, "another tab is shown");
}

static void viewGone(gpointer data, GObject* gone)
{
    (void)data;
    (void)gone;
    pending.view = NULL; /* finalizing: nothing more to undo on it */
    finish(NULL, "its tab closed");
}

static void onLoadChanged(WebKitWebView* view, WebKitLoadEvent event, gpointer data)
{
    (void)view;
    (void)data;
    if (event == WEBKIT_LOAD_COMMITTED)
        finish(NULL, "the page went to another address");
}

static void onTerminated(WebKitWebView* view, WebKitWebProcessTerminationReason reason, gpointer data)
{
    (void)view;
    (void)reason;
    (void)data;
    finish(NULL, "the page's WebProcess ended");
}

static char* siteOf(WebKitWebView* view)
{
    const char* uri = webkit_web_view_get_uri(view);
    GUri* parsed = uri ? g_uri_parse(uri, G_URI_FLAGS_NONE, NULL) : NULL;
    const char* host = parsed ? g_uri_get_host(parsed) : NULL;
    char* site = host && *host ? g_strdup(g_str_has_prefix(host, "www.") ? host + 4 : host) : NULL;
    if (parsed)
        g_uri_unref(parsed);
    return site;
}

static gboolean onRunFileChooser(WebKitWebView* view, WebKitFileChooserRequest* request, gpointer data)
{
    (void)data;
    if (pending.request)
        finish(NULL, "the page asked again");
    if (view != ps5wk_browser_active_view()) {
        /* WebKit asks only after a user gesture: a hidden tab has none */
        webkit_file_chooser_request_cancel(request);
        spike_log("[filepick] a hidden tab asked: cancelled");
        return TRUE;
    }
    pending.request = g_object_ref(request);
    pending.view = view;
    pending.multiple = webkit_file_chooser_request_get_select_multiple(request);
    pending.site = siteOf(view);
    const char* const* types = webkit_file_chooser_request_get_mime_types(request);
    if (types && types[0]) {
        GPtrArray* lower = g_ptr_array_new();
        for (const char* const* t = types; *t; t++)
            g_ptr_array_add(lower, g_ascii_strdown(*t, -1));
        g_ptr_array_add(lower, NULL);
        pending.accept = (char**)g_ptr_array_free(lower, FALSE);
    }
    describeAccept();
    g_object_weak_ref(G_OBJECT(view), viewGone, NULL);
    g_signal_connect(view, "load-changed", G_CALLBACK(onLoadChanged), &pending);
    g_signal_connect(view, "web-process-terminated", G_CALLBACK(onTerminated), &pending);
    spike_log("[filepick] the page asks for %s%s%s", pending.multiple ? "files" : "a file", pending.acceptText[0] ? ": " : "",
        pending.acceptText);

    const char* folder = lastFolder ? lastFolder : ps5wk_profile_downloads_dir();
    if (!ps5wk_browser_pick_file(folder))
        finish(NULL, "the menu can't open now");
    return TRUE;
}

void ps5wk_filepick_connect(WebKitWebView* view)
{
    g_signal_connect(view, "run-file-chooser", G_CALLBACK(onRunFileChooser), NULL);
}

void ps5wk_filepick_json(GString* out)
{
    g_string_append_printf(out, "{\"pending\":%s,\"multiple\":%s,\"accept\":", pending.request ? "true" : "false",
        pending.multiple ? "true" : "false");
    ps5wk_json_string(out, pending.acceptText);
    g_string_append(out, "}");
}
