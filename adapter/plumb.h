// The script's plumb helpers (main.cpp, tests/plumb_test.c): building the
// drop message for SolarOS's plumb service, in the /.plumb grammar of
// doc/design/plumb.md. The dispatcher resolves the destination through its
// routes and targets: the `to:` address, a `url:` scheme, or the `path:`
// extension, and hands the request to the target's open file or command
// line. Scripts are background producers: the message reaches the target
// without taking the display, unless the script writes `focus: yes` itself.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "solar_os_native_storage_abi.h"

// the message cap of the /.plumb grammar
#define PLUMB_MESSAGE_MAX 2048

// The drop sender for a script path: the file's basename without its
// trailing .sc or .bin, lowercased onto the sender grammar
// ^[a-z0-9-]{1,24}$ (any other byte becomes '-'), as a ROM's slug is for
// Uxn. A name that leaves nothing usable sends as "livescript".
static void plumbSender(const char *path, char *out, size_t cap)
{
    const char *slash = strrchr(path != NULL ? path : "", '/');
    const char *base = slash != NULL ? slash + 1 : (path != NULL ? path : "");
    size_t used = 0;
    if (out == NULL || cap == 0)
        return;
    while (*base != 0 && strcmp(base, ".sc") != 0 && strcmp(base, ".bin") != 0)
    {
        char c = *base;
        if (c >= 'A' && c <= 'Z')
            c = (char)(c - 'A' + 'a');
        if ((c < 'a' || c > 'z') && (c < '0' || c > '9') && c != '-')
            c = '-';
        if (used + 1 >= cap)
            break;
        out[used++] = c;
        base++;
    }
    if (used == 0)
    {
        snprintf(out, cap, "livescript");
        return;
    }
    out[used] = 0;
}

// true when the message's header (the text before the first empty line)
// carries the key, so the dispatcher takes the script's word for it
static bool plumbHasHeader(const char *message, const char *key)
{
    const size_t keyLength = strlen(key);
    const char *line = message;
    if (message == NULL || key == NULL)
        return false;
    for (;;)
    {
        const char *end = strchr(line, '\n');
        const size_t length = end != NULL ? (size_t)(end - line) : strlen(line);
        if (length == 0)
            break; // the first empty line ends the header
        if (length > keyLength && strncmp(line, key, keyLength) == 0 && line[keyLength] == ':')
            return true;
        if (end == NULL)
            break;
        line = end + 1;
    }
    return false;
}

// The message to post: `wdir:<script dir>` ahead of the script's headers
// when the message names no `wdir` and the script path has a directory, so
// that a relative `path:` lands next to the script, as loadFile() finds
// files; an absolute path passes as it is. Over the cap with the wdir line,
// the message goes as it is and the dispatcher judges it. Writes at most
// cap-1 bytes and returns the message length, or 0 when the message is
// empty, over the message cap, or does not fit in cap. The sender is
// plumbSender()'s, for the drop slot and the routing log.
static size_t plumbBuild(const char *path, const char *message, char *out, size_t cap,
                         char *sender, size_t senderCap)
{
    char dir[SOLAR_OS_NATIVE_STORAGE_PATH_MAX] = "";
    size_t prefix = 0;
    size_t length;
    if (message == NULL || out == NULL || cap == 0)
        return 0;
    length = strlen(message);
    if (length == 0 || length > PLUMB_MESSAGE_MAX || length + 1 > cap)
        return 0;
    plumbSender(path, sender, senderCap);
    const char *slash = strrchr(path != NULL ? path : "", '/');
    if (slash != NULL && !plumbHasHeader(message, "wdir"))
    {
        snprintf(dir, sizeof(dir), "%.*s", slash == path ? 1 : (int)(slash - path), path);
        if (length + strlen(dir) + 7 <= PLUMB_MESSAGE_MAX) // "wdir:" + dir + '\n'
            prefix = 5 + strlen(dir) + 1;
    }
    if (prefix + length + 1 > cap)
        prefix = 0;
    if (prefix != 0)
        snprintf(out, prefix + 1, "wdir:%s\n", dir);
    memcpy(out + prefix, message, length + 1);
    return prefix + length;
}
