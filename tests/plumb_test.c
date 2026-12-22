/* Host test for the script's plumb helpers (adapter/plumb.h), no device
 * required: the sender slug, the header scan, and the message built for the
 * /.plumb grammar. cc -I<solar_os>/include plumb_test.c -o plumb_test */
#include "../adapter/plumb.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void senderIs(const char *path, const char *want)
{
    char out[25];
    plumbSender(path, out, sizeof(out));
    assert(!strcmp(out, want));
    printf("  sender %-28s -> %s\n", path && *path ? path : "(null)", out);
}

static void senderCaps(void)
{
    /* a long name truncates onto the sender grammar's 24 bytes */
    char out[25];
    plumbSender("/sdcard/scripts/abcdefghijklmnopqrstuvwxyz.sc", out, sizeof(out));
    assert(!strcmp(out, "abcdefghijklmnopqrstuvwx"));
    assert(sizeof(out) - 1 == 24);
    printf("  sender truncation -> %s\n", out);
}

static void headerIs(const char *message, const char *key, bool want)
{
    assert(plumbHasHeader(message, key) == want);
    printf("  header %s in \"%.*s\" -> %d\n", key,
           (int)strnlen(message, 24), message, want);
}

static void buildIs(const char *path, const char *message, const char *want)
{
    char out[PLUMB_MESSAGE_MAX + 1];
    const size_t length = plumbBuild(path, message, out, sizeof(out));
    assert(length == strlen(want));
    assert(!strncmp(out, want, length));
    assert(out[length] == 0);
    printf("  build: \"%.*s\" (%zu)\n", (int)strnlen(out, 40), out, length);
}

int main(void)
{
    printf("plumb_test:\n");

    /* the sender: the script's name without .sc/.bin, lowercased onto the
     * grammar; other bytes become '-'; nothing usable sends as livescript */
    senderIs("/sdcard/scripts/demo.sc", "demo");
    senderIs("/sdcard/scripts/game.bin", "game");
    senderIs("/sdcard/scripts/my.tool.sc", "my-tool");
    senderIs("/flash/A B.C.sc", "a-b-c");
    senderIs("foo", "foo");
    senderIs("/x/.sc", "livescript");
    senderIs("/x/.bin", "livescript");
    senderIs("", "livescript");
    senderIs(NULL, "livescript");
    senderCaps();

    /* the header scan covers the header only, before the first empty line */
    headerIs("wdir: /sdcard\npath: x\n", "wdir", true);
    headerIs("path: x\n\nwdir: /sdcard\n", "wdir", false);
    headerIs("path: x\n", "wdir", false);
    headerIs("wdirx: /sdcard\n", "wdir", false);
    headerIs("\nbody", "wdir", false);
    headerIs("wdir:", "wdir", true); // present but empty: the script's word, the dispatcher judges it
    headerIs("", "wdir", false);

    /* the built message: the script's directory as wdir ahead of the
     * script's own headers, so a relative path lands next to the script */
    buildIs("/sdcard/scripts/demo.sc", "path: notes/todo.md\n",
            "wdir:/sdcard/scripts\npath: notes/todo.md\n");
    buildIs("/sdcard/scripts/demo.sc", "to: edit\npath: plumb.sc\nfocus: yes\n",
            "wdir:/sdcard/scripts\nto: edit\npath: plumb.sc\nfocus: yes\n");
    buildIs("/x/demo.sc", "\nbody only", "wdir:/x\n\nbody only");

    /* the script's own wdir stands; a path with no directory sends none */
    buildIs("/sdcard/scripts/demo.sc", "wdir: /elsewhere\npath: x\n",
            "wdir: /elsewhere\npath: x\n");
    buildIs("demo.sc", "path: notes/todo.md\n", "path: notes/todo.md\n");
    buildIs(NULL, "path: notes/todo.md\n", "path: notes/todo.md\n");

    /* caps: an empty or over-cap message is not built; a message that fits
     * the cap alone goes as it is when the wdir line would push it over */
    {
        char out[PLUMB_MESSAGE_MAX + 1];
        char big[PLUMB_MESSAGE_MAX + 2];
        memset(big, 'x', sizeof(big) - 1);
        big[sizeof(big) - 1] = 0;
        assert(plumbBuild("/x/demo.sc", "", out, sizeof(out)) == 0);
        assert(plumbBuild("/x/demo.sc", big, out, sizeof(out)) == 0);
        printf("  empty and over-cap messages rejected\n");

        char edge[PLUMB_MESSAGE_MAX + 1];
        memset(edge, 'y', sizeof(edge) - 1);
        edge[sizeof(edge) - 1] = 0;
        const size_t length = plumbBuild("/sdcard/scripts/demo.sc", edge, out, sizeof(out));
        assert(length == PLUMB_MESSAGE_MAX);
        assert(!strncmp(out, edge, length));
        printf("  cap-filling message goes as it is (%zu bytes)\n", length);

        /* a caller's buffer too small for the whole message: rejected */
        char small[16];
        assert(plumbBuild("/x/demo.sc", "path: notes/todo.md\n", small, sizeof(small)) == 0);
        printf("  small caller buffer rejected\n");
    }

    printf("plumb_test: ok\n");
    return 0;
}
