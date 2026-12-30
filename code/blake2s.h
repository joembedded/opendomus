/* OpenDomus: unkeyed BLAKE2s (RFC 7693) and unpadded Base64.
 * (C) 2026 https://OpenDomus.de - MIT License
 * SPDX-License-Identifier: MIT
 */
#ifndef OD_BLAKE2S_H
#define OD_BLAKE2S_H

#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t  b[64];
    uint32_t h[8];
    uint32_t t[2];
    size_t   c;
    size_t   outlen;
} blake2s_ctx;

static const uint32_t blake2s_iv[8] = {
    0x6A09E667U, 0xBB67AE85U, 0x3C6EF372U, 0xA54FF53AU,
    0x510E527FU, 0x9B05688CU, 0x1F83D9ABU, 0x5BE0CD19U
};

static const uint8_t blake2s_sigma[10][16] = {
    {  0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15 },
    { 14, 10,  4,  8,  9, 15, 13,  6,  1, 12,  0,  2, 11,  7,  5,  3 },
    { 11,  8, 12,  0,  5,  2, 15, 13, 10, 14,  3,  6,  7,  1,  9,  4 },
    {  7,  9,  3,  1, 13, 12, 11, 14,  2,  6,  5, 10,  4,  0, 15,  8 },
    {  9,  0,  5,  7,  2,  4, 10, 15, 14,  1, 11, 12,  6,  8,  3, 13 },
    {  2, 12,  6, 10,  0, 11,  8,  3,  4, 13,  7,  5, 15, 14,  1,  9 },
    { 12,  5,  1, 15, 14, 13,  4, 10,  0,  7,  6,  3,  9,  2,  8, 11 },
    { 13, 11,  7, 14, 12,  1,  3,  9,  5,  0, 15,  4,  8,  6,  2, 10 },
    {  6, 15, 14,  9, 11,  3,  0,  8, 12,  2, 13,  7,  1,  4, 10,  5 },
    { 10,  2,  8,  4,  7,  6,  1,  5, 15, 11,  9, 14,  3, 12, 13,  0 }
};

static uint32_t rotr32(uint32_t x, unsigned int n) {
    return (x >> n) | (x << (32U - n));
}

static uint32_t load32_le(const uint8_t *p) {
    return ((uint32_t)p[0])        |
           ((uint32_t)p[1] << 8U)  |
           ((uint32_t)p[2] << 16U) |
           ((uint32_t)p[3] << 24U);
}

static void b2s_g(uint32_t v[16], int a, int b, int c, int d,
                  uint32_t x, uint32_t y) {
    v[a] = v[a] + v[b] + x;
    v[d] = rotr32(v[d] ^ v[a], 16U);
    v[c] = v[c] + v[d];
    v[b] = rotr32(v[b] ^ v[c], 12U);
    v[a] = v[a] + v[b] + y;
    v[d] = rotr32(v[d] ^ v[a], 8U);
    v[c] = v[c] + v[d];
    v[b] = rotr32(v[b] ^ v[c], 7U);
}

static void blake2s_compress(blake2s_ctx *ctx, int last) {
    uint32_t v[16];
    uint32_t m[16];
    size_t i;

    for (i = 0; i < 8; ++i) {
        v[i]     = ctx->h[i];
        v[i + 8] = blake2s_iv[i];
    }
    v[12] ^= ctx->t[0];
    v[13] ^= ctx->t[1];
    if (last) {
        v[14] = ~v[14];
    }

    for (i = 0; i < 16; ++i) {
        m[i] = load32_le(&ctx->b[4 * i]);
    }

    for (i = 0; i < 10; ++i) {
        const uint8_t *s = blake2s_sigma[i];
        b2s_g(v, 0, 4,  8, 12, m[s[ 0]], m[s[ 1]]);
        b2s_g(v, 1, 5,  9, 13, m[s[ 2]], m[s[ 3]]);
        b2s_g(v, 2, 6, 10, 14, m[s[ 4]], m[s[ 5]]);
        b2s_g(v, 3, 7, 11, 15, m[s[ 6]], m[s[ 7]]);
        b2s_g(v, 0, 5, 10, 15, m[s[ 8]], m[s[ 9]]);
        b2s_g(v, 1, 6, 11, 12, m[s[10]], m[s[11]]);
        b2s_g(v, 2, 7,  8, 13, m[s[12]], m[s[13]]);
        b2s_g(v, 3, 4,  9, 14, m[s[14]], m[s[15]]);
    }

    for (i = 0; i < 8; ++i) {
        ctx->h[i] ^= v[i] ^ v[i + 8];
    }
}

static int blake2s_init(blake2s_ctx *ctx, size_t outlen) {
    size_t i;
    if (outlen == 0 || outlen > 32) {
        return -1;
    }
    for (i = 0; i < 8; ++i) {
        ctx->h[i] = blake2s_iv[i];
    }
    ctx->h[0]   ^= 0x01010000U ^ (uint32_t)outlen;
    ctx->t[0]    = 0;
    ctx->t[1]    = 0;
    ctx->c       = 0;
    ctx->outlen  = outlen;
    return 0;
}

static void blake2s_update(blake2s_ctx *ctx, const void *in, size_t inlen) {
    const uint8_t *p = (const uint8_t *)in;
    size_t i;
    for (i = 0; i < inlen; ++i) {
        if (ctx->c == 64) {
            ctx->t[0] += 64U;
            if (ctx->t[0] < 64U) {
                ctx->t[1]++;
            }
            blake2s_compress(ctx, 0);
            ctx->c = 0;
        }
        ctx->b[ctx->c++] = p[i];
    }
}

static void blake2s_final(blake2s_ctx *ctx, uint8_t *out) {
    size_t i;
    ctx->t[0] += (uint32_t)ctx->c;
    if (ctx->t[0] < (uint32_t)ctx->c) {
        ctx->t[1]++;
    }
    while (ctx->c < 64) {
        ctx->b[ctx->c++] = 0;
    }
    blake2s_compress(ctx, 1);

    for (i = 0; i < ctx->outlen; ++i) {
        out[i] = (uint8_t)((ctx->h[i >> 2] >> (8U * (i & 3U))) & 0xFFU);
    }
}

/* Standard Base64 (RFC 4648), omitting the trailing '=' characters. */
static void base64_unpadded(const uint8_t *data, size_t length, char *out) {
    static const char alphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    for (size_t i = 0; i < length; i += 3) {
        size_t remaining = length - i;
        uint32_t block = (uint32_t)data[i] << 16;
        if (remaining > 1) block |= (uint32_t)data[i + 1] << 8;
        if (remaining > 2) block |= data[i + 2];

        *out++ = alphabet[block >> 18];
        *out++ = alphabet[(block >> 12) & 63U];
        if (remaining > 1) *out++ = alphabet[(block >> 6) & 63U];
        if (remaining > 2) *out++ = alphabet[block & 63U];
    }
    *out = '\0';
}

#endif
