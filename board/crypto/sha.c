/* sha.c
**
** Copyright 2013, The Android Open Source Project
**
** Redistribution and use in source and binary forms, with or without
** modification, are permitted provided that the following conditions are met:
**     * Redistributions of source code must retain the above copyright
**       notice, this list of conditions and the following disclaimer.
**     * Redistributions in binary form must reproduce the above copyright
**       notice, this list of conditions and the following disclaimer in the
**       documentation and/or other materials provided with the distribution.
**     * Neither the name of Google Inc. nor the names of its contributors may
**       be used to endorse or promote products derived from this software
**       without specific prior written permission.
**
** THIS SOFTWARE IS PROVIDED BY Google Inc. ``AS IS'' AND ANY EXPRESS OR
** IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED WARRANTIES OF
** MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO
** EVENT SHALL Google Inc. BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
** SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
** PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
** OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
** WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
** OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF
** ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
*/

// Optimized for minimal code size.

#include "sha.h"

static inline uint32_t rol(uint32_t bits, uint32_t value) {
    return (value << bits) | (value >> (32U - bits));
}

static void SHA1_Transform(SHA_CTX* ctx) {
    uint32_t W[80] = {0};
    const uint8_t* p = ctx->buf;

    for (uint32_t t = 0U; t < 16U; ++t) {
        W[t] = ((uint32_t)p[0] << 24U) | ((uint32_t)p[1] << 16U) | ((uint32_t)p[2] << 8U) | (uint32_t)p[3];
        p = &p[4];
    }

    for (uint32_t t = 16U; t < 80U; ++t) {
        W[t] = rol(1U, W[t - 3U] ^ W[t - 8U] ^ W[t - 14U] ^ W[t - 16U]);
    }

    uint32_t A = ctx->state[0];
    uint32_t B = ctx->state[1];
    uint32_t C = ctx->state[2];
    uint32_t D = ctx->state[3];
    uint32_t E = ctx->state[4];

    for (uint32_t t = 0U; t < 80U; ++t) {
        uint32_t tmp = rol(5U, A) + E + W[t];

        if (t < 20U) {
            tmp += (D ^ (B & (C ^ D))) + 0x5A827999U;
        } else if (t < 40U) {
            tmp += (B ^ C ^ D) + 0x6ED9EBA1U;
        } else if (t < 60U) {
            tmp += ((B & C) | (D & (B | C))) + 0x8F1BBCDCU;
        } else {
            tmp += (B ^ C ^ D) + 0xCA62C1D6U;
        }

        E = D;
        D = C;
        C = rol(30U, B);
        B = A;
        A = tmp;
    }

    ctx->state[0] += A;
    ctx->state[1] += B;
    ctx->state[2] += C;
    ctx->state[3] += D;
    ctx->state[4] += E;
}

void SHA_init(SHA_CTX* ctx) {
    ctx->state[0] = 0x67452301U;
    ctx->state[1] = 0xEFCDAB89U;
    ctx->state[2] = 0x98BADCFEU;
    ctx->state[3] = 0x10325476U;
    ctx->state[4] = 0xC3D2E1F0U;
    ctx->count = 0U;
}

void SHA_update(SHA_CTX* ctx, uint8_t data) {
    uint32_t pos = (uint32_t)ctx->count % SHA_BLOCK_SIZE;

    ctx->buf[pos] = data;
    ctx->count += 1U;

    if (pos == (SHA_BLOCK_SIZE - 1U)) {
        SHA1_Transform(ctx);
    }
}

void SHA_final(SHA_CTX* ctx, uint8_t digest[SHA_DIGEST_SIZE]) {
    uint64_t cnt = ctx->count * 8U;  // in bits

    SHA_update(ctx, 0x80U);
    while ((ctx->count % SHA_BLOCK_SIZE) != 56U) {
        SHA_update(ctx, 0U);
    }

    // the length, big endian. A shift by a variable count would need libgcc.a
    for (uint32_t i = 0U; i < 8U; ++i) {
        SHA_update(ctx, (uint8_t)(cnt >> 56U));
        cnt <<= 8U;
    }

    for (uint32_t i = 0U; i < 5U; ++i) {
        digest[i * 4U] = (uint8_t)(ctx->state[i] >> 24U);
        digest[(i * 4U) + 1U] = (uint8_t)(ctx->state[i] >> 16U);
        digest[(i * 4U) + 2U] = (uint8_t)(ctx->state[i] >> 8U);
        digest[(i * 4U) + 3U] = (uint8_t)ctx->state[i];
    }
}
