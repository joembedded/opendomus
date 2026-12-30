/*
 * blake2s_console.c - Compute an unkeyed BLAKE2s digest (RFC 7693) for text.
 * Print the digest in hexadecimal and unpadded Base64 to verify OpenDomus tags.
 *
 * Usage: blake2s_console <text> <digest_bytes> (1-32 bytes, OpenDomus 2-16)
 * PowerShell: .\blake2s_console.exe '$?I' 3 prints the Base64 tag +Ey/
 * Use single quotes to pass $? literally. Include the frame start but omit
 * the @ separator, tag and terminating CR.
 *
 * MSVC: cl /TC /std:c17 /W4 /O2 /MT blake2s_console.c
 *      (Requires PATH to include cl.exe, e.g. & "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation)
 * GCC:  gcc -std=c17 -Wall -Wextra -O2 blake2s_console.c -o blake2s_console
 *
 * (C) 2026 https://OpenDomus.de - MIT License
 * SPDX-License-Identifier: MIT
 */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../blake2s.h"
#include "../opendomus_version.h"

int main(int argc, char *argv[]) {
    char *endptr = NULL;
    long outlen;
    blake2s_ctx ctx;
    uint8_t digest[32];
    size_t i;

    fprintf(stderr, OD_BANNER "\n");
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <text> <digest_bytes> (1-32, OD-Bus: 2-16)\n", argv[0]);
        fprintf(stderr, "PowerShell: Use single quotes, e.g. .\\blake2s_console.exe '$?I' 3\n");
        return 1;
    }

    errno = 0;
    outlen = strtol(argv[2], &endptr, 10);
    if (errno != 0 || endptr == argv[2] || *endptr != '\0' || outlen < 1 || outlen > 32) {
        fprintf(stderr, "Error: Digest length must be an integer from 1 to 32 bytes (OD-Bus: 2-16).\n");
        return 1;
    }

    if (blake2s_init(&ctx, (size_t)outlen) != 0) {
        return 1;
    }
    blake2s_update(&ctx, argv[1], strlen(argv[1]));
    blake2s_final(&ctx, digest);

    printf("Input: `%s` (BLAKE32s-Len: %ld)\n", argv[1], outlen);

    printf("HEX:    ");
    for (i = 0; i < (size_t)outlen; ++i) {
        printf("%02x", (unsigned int)digest[i]);
    }
    putchar('\n');
    printf("BASE64: ");
    char encoded[44];
    base64_unpadded(digest, (size_t)outlen, encoded);
    puts(encoded);
    return 0;
}
