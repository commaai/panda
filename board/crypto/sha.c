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

// Reduced from mincrypt to the one-shot hash that the bootstub uses. Optimized for minimal code size.

#include "sha.h"

typedef struct {
  uint32_t state[5];
  uint32_t w[16];   // the current block, as big endian words
  uint32_t count;   // bytes so far
} sha_ctx;

static uint32_t rol(uint32_t value, uint32_t bits) {
  return (value << bits) | (value >> (32U - bits));
}

static void sha_transform(sha_ctx *ctx) {
  uint32_t a = ctx->state[0];
  uint32_t b = ctx->state[1];
  uint32_t c = ctx->state[2];
  uint32_t d = ctx->state[3];
  uint32_t e = ctx->state[4];

  for (uint32_t t = 0U; t < 80U; t++) {
    // the message schedule only looks back 16 words, so it's expanded in place
    if (t >= 16U) {
      uint32_t x = ctx->w[(t + 13U) % 16U] ^ ctx->w[(t + 8U) % 16U] ^ ctx->w[(t + 2U) % 16U] ^ ctx->w[t % 16U];
      ctx->w[t % 16U] = rol(x, 1U);
    }

    uint32_t tmp = rol(a, 5U) + e + ctx->w[t % 16U];
    if (t < 20U) {
      tmp += (d ^ (b & (c ^ d))) + 0x5A827999U;
    } else if (t < 40U) {
      tmp += (b ^ c ^ d) + 0x6ED9EBA1U;
    } else if (t < 60U) {
      tmp += ((b & c) | (d & (b | c))) + 0x8F1BBCDCU;
    } else {
      tmp += (b ^ c ^ d) + 0xCA62C1D6U;
    }

    e = d;
    d = c;
    c = rol(b, 30U);
    b = a;
    a = tmp;
  }

  ctx->state[0] += a;
  ctx->state[1] += b;
  ctx->state[2] += c;
  ctx->state[3] += d;
  ctx->state[4] += e;
}

static void sha_update(sha_ctx *ctx, uint8_t byte) {
  uint32_t i = (ctx->count / 4U) % 16U;
  ctx->w[i] = (ctx->w[i] << 8U) | byte;
  ctx->count += 1U;
  if ((ctx->count % 64U) == 0U) {
    sha_transform(ctx);
  }
}

void SHA_hash(const uint8_t *data, uint32_t len, uint8_t *digest) {
  sha_ctx ctx = {
    .state = {0x67452301U, 0xEFCDAB89U, 0x98BADCFEU, 0x10325476U, 0xC3D2E1F0U},
    .w = {0},
    .count = 0U,
  };

  for (uint32_t i = 0U; i < len; i++) {
    sha_update(&ctx, data[i]);
  }

  // pad with a 1 bit and zeros up to the length in bits, 64 bits big endian
  sha_update(&ctx, 0x80U);
  while ((ctx.count % 64U) != 56U) {
    sha_update(&ctx, 0U);
  }
  const uint32_t bits[2] = {len >> 29U, len << 3U};
  for (uint32_t i = 0U; i < 8U; i++) {
    sha_update(&ctx, (uint8_t)(bits[i / 4U] >> (24U - (8U * (i % 4U)))));
  }

  for (uint32_t i = 0U; i < SHA_DIGEST_SIZE; i++) {
    digest[i] = (uint8_t)(ctx.state[i / 4U] >> (24U - (8U * (i % 4U))));
  }
}
