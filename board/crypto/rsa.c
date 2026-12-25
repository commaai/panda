/* rsa.c
**
** Copyright 2012, The Android Open Source Project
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

// Reduced from mincrypt to what sign.py makes: 1024 bit keys, an exponent of 65537 and SHA-1 digests.

#include "rsa.h"
#include "sha.h"

// a[] -= mod
static void subM(const RSAPublicKey *key, uint32_t *a) {
  uint32_t borrow = 0U;
  for (uint32_t i = 0U; i < RSANUMWORDS; i++) {
    uint64_t diff = (uint64_t)a[i] - key->n[i] - borrow;
    a[i] = (uint32_t)diff;
    borrow = (uint32_t)(diff >> 32U) & 1U;
  }
}

// return a[] >= mod
static bool geM(const RSAPublicKey *key, const uint32_t *a) {
  // the most significant word that differs decides
  bool ge = true;
  for (uint32_t i = 0U; i < RSANUMWORDS; i++) {
    if (a[i] != key->n[i]) {
      ge = a[i] > key->n[i];
    }
  }
  return ge;
}

// montgomery c[] += a * b[] / R % mod
static void montMulAdd(const RSAPublicKey *key, uint32_t *c, uint32_t a, const uint32_t *b) {
  uint64_t A = ((uint64_t)a * b[0]) + c[0];
  uint32_t d0 = (uint32_t)A * key->n0inv;
  uint64_t B = ((uint64_t)d0 * key->n[0]) + (uint32_t)A;

  for (uint32_t i = 1U; i < RSANUMWORDS; i++) {
    A = (A >> 32U) + ((uint64_t)a * b[i]) + c[i];
    B = (B >> 32U) + ((uint64_t)d0 * key->n[i]) + (uint32_t)A;
    c[i - 1U] = (uint32_t)B;
  }

  A = (A >> 32U) + (B >> 32U);
  c[RSANUMWORDS - 1U] = (uint32_t)A;

  if ((A >> 32U) != 0U) {
    subM(key, c);
  }
}

// montgomery c[] = a[] * b[] / R % mod
static void montMul(const RSAPublicKey *key, uint32_t *c, const uint32_t *a, const uint32_t *b) {
  for (uint32_t i = 0U; i < RSANUMWORDS; i++) {
    c[i] = 0U;
  }
  for (uint32_t i = 0U; i < RSANUMWORDS; i++) {
    montMulAdd(key, c, a[i], b);
  }
}

// In-place public exponentiation of a little endian word array.
static void modpow(const RSAPublicKey *key, uint32_t *inout) {
  uint32_t aR[RSANUMWORDS] = {0};
  uint32_t aaR[RSANUMWORDS] = {0};

  montMul(key, aR, inout, key->rr);  // aR = a * RR / R mod M
  for (uint32_t i = 0U; i < 8U; i++) {
    montMul(key, aaR, aR, aR);   // aaR = aR * aR / R mod M
    montMul(key, aR, aaR, aaR);  // aR = aaR * aaR / R mod M
  }
  montMul(key, aaR, aR, inout);  // aaR = aR * a / R mod M

  // Make sure the result < mod; it's at most 1x mod too large.
  if (geM(key, aaR)) {
    subM(key, aaR);
  }

  for (uint32_t i = 0U; i < RSANUMWORDS; i++) {
    inout[i] = aaR[i];
  }
}

// Byte i of the signed message: PKCS1.5 signature padding without the ASN.1 header, then the digest.
static uint8_t padded_byte(const uint8_t *digest, uint32_t i) {
  const uint32_t padding_len = RSANUMBYTES - SHA_DIGEST_SIZE;
  uint8_t ret;
  if (i >= padding_len) {
    ret = digest[i - padding_len];
  } else if (i == 1U) {
    ret = 0x01U;
  } else if ((i == 0U) || (i == (padding_len - 1U))) {
    ret = 0x00U;
  } else {
    ret = 0xFFU;
  }
  return ret;
}

bool RSA_verify(const RSAPublicKey *key, const uint8_t *signature, const uint8_t *digest) {
  // The signature is a big endian byte array.
  uint32_t message[RSANUMWORDS] = {0};
  for (uint32_t i = 0U; i < RSANUMBYTES; i++) {
    uint32_t word = RSANUMWORDS - 1U - (i / 4U);
    message[word] = (message[word] << 8U) | signature[i];
  }

  modpow(key, message);

  bool valid = true;
  for (uint32_t i = 0U; i < RSANUMBYTES; i++) {
    uint8_t byte = (uint8_t)(message[RSANUMWORDS - 1U - (i / 4U)] >> (24U - (8U * (i % 4U))));
    if (byte != padded_byte(digest, i)) {
      valid = false;
    }
  }
  return valid;
}
