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

#include "rsa.h"

// a[] -= mod
static void subM(const RSAPublicKey* key,
                 uint32_t a[RSANUMWORDS]) {
    uint32_t borrow = 0U;
    for (uint32_t i = 0U; i < RSANUMWORDS; ++i) {
        // the upper word is 0, or all ones when the subtraction borrows
        uint64_t diff = (uint64_t)a[i] - key->n[i] - borrow;
        a[i] = (uint32_t)diff;
        borrow = (uint32_t)(diff >> 32U) & 1U;
    }
}

// return a[] >= mod
static bool geM(const RSAPublicKey* key,
                const uint32_t a[RSANUMWORDS]) {
    uint32_t i = RSANUMWORDS - 1U;
    while ((i > 0U) && (a[i] == key->n[i])) {
        --i;
    }
    return a[i] >= key->n[i];
}

// montgomery c[] += a * b[] / R % mod
static void montMulAdd(const RSAPublicKey* key,
                       uint32_t c[RSANUMWORDS],
                       uint32_t a,
                       const uint32_t b[RSANUMWORDS]) {
    uint64_t sum = ((uint64_t)a * b[0]) + c[0];
    uint32_t d0 = (uint32_t)sum * key->n0inv;
    uint64_t red = ((uint64_t)d0 * key->n[0]) + (uint32_t)sum;

    for (uint32_t i = 1U; i < RSANUMWORDS; ++i) {
        sum = (sum >> 32U) + ((uint64_t)a * b[i]) + c[i];
        red = (red >> 32U) + ((uint64_t)d0 * key->n[i]) + (uint32_t)sum;
        c[i - 1U] = (uint32_t)red;
    }

    sum = (sum >> 32U) + (red >> 32U);

    c[RSANUMWORDS - 1U] = (uint32_t)sum;

    if ((sum >> 32U) != 0U) {
        subM(key, c);
    }
}

// montgomery c[] = a[] * b[] / R % mod
static void montMul(const RSAPublicKey* key,
                    uint32_t c[RSANUMWORDS],
                    const uint32_t a[RSANUMWORDS],
                    const uint32_t b[RSANUMWORDS]) {
    for (uint32_t i = 0U; i < RSANUMWORDS; ++i) {
        c[i] = 0U;
    }
    for (uint32_t i = 0U; i < RSANUMWORDS; ++i) {
        montMulAdd(key, c, a[i], b);
    }
}

// In-place public exponentiation.
// Input and output big-endian byte array in inout.
static void modpow(const RSAPublicKey* key,
                   uint8_t inout[RSANUMBYTES]) {
    uint32_t a[RSANUMWORDS] = {0};
    uint32_t aR[RSANUMWORDS] = {0};
    uint32_t aaR[RSANUMWORDS] = {0};

    // Convert from big endian byte array to little endian word array.
    for (uint32_t i = 0U; i < RSANUMWORDS; ++i) {
        uint32_t pos = (RSANUMWORDS - 1U - i) * 4U;
        a[i] = ((uint32_t)inout[pos] << 24U) |
               ((uint32_t)inout[pos + 1U] << 16U) |
               ((uint32_t)inout[pos + 2U] << 8U) |
               (uint32_t)inout[pos + 3U];
    }

    montMul(key, aR, a, key->rr);  // aR = a * RR / R mod M

    // Both exponents are 2^k + 1: k squarings, 1 for 3 and 16 for 65537, then a multiplication.
    for (uint32_t e = key->exponent; e > 1U; e >>= 1U) {
        montMul(key, aaR, aR, aR);  // aaR = aR * aR / R mod M
        for (uint32_t i = 0U; i < RSANUMWORDS; ++i) {
            aR[i] = aaR[i];
        }
    }
    montMul(key, aaR, aR, a);  // aaR = aR * a / R mod M, which is no longer in Montgomery form

    // Make sure aaR < mod; aaR is at most 1x mod too large.
    if (geM(key, aaR)) {
        subM(key, aaR);
    }

    // Convert to bigendian byte array
    for (uint32_t i = 0U; i < RSANUMWORDS; ++i) {
        uint32_t pos = (RSANUMWORDS - 1U - i) * 4U;
        inout[pos] = (uint8_t)(aaR[i] >> 24U);
        inout[pos + 1U] = (uint8_t)(aaR[i] >> 16U);
        inout[pos + 2U] = (uint8_t)(aaR[i] >> 8U);
        inout[pos + 3U] = (uint8_t)aaR[i];
    }
}

// Verify a 1024-bit RSA PKCS1.5 signature against an expected SHA-1 hash.
// Both e=3 and e=65537 are supported.
//
// Returns true on successful verification, false on failure.
bool RSA_verify(const RSAPublicKey *key,
                const uint8_t signature[RSANUMBYTES],
                uint32_t len,
                const uint8_t hash[SHA_DIGEST_SIZE],
                uint32_t hash_len) {
    // Expected signature padding bytes. They have no ASN1 prefix that names the hash.
    static const uint8_t sha_padding_1024[RSANUMBYTES] = {
        0x00U, 0x01U, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU, 0xFFU,
        0xFFU, 0xFFU, 0xFFU, 0x00U,

        // 20 bytes of hash go here.
        0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U, 0U
    };
    uint8_t buf[RSANUMBYTES] = {0};

    if (key->len != RSANUMWORDS) {
        return false;  // Wrong key passed in.
    }

    if (len != RSANUMBYTES) {
        return false;  // Wrong input length.
    }

    if (hash_len != SHA_DIGEST_SIZE) {
        return false;  // Unsupported hash.
    }

    for (uint32_t i = 0U; i < RSANUMBYTES; ++i) {  // Copy input to local workspace.
        buf[i] = signature[i];
    }

    modpow(key, buf);  // In-place exponentiation.

    // Xor sha portion, so it all becomes 00 iff equal.
    for (uint32_t i = 0U; i < SHA_DIGEST_SIZE; ++i) {
        buf[RSANUMBYTES - SHA_DIGEST_SIZE + i] ^= hash[i];
    }

    for (uint32_t i = 0U; i < RSANUMBYTES; ++i) {
        if (buf[i] != sha_padding_1024[i]) {
            return false;
        }
    }

    // All checked out OK, unless the exponent is unsupported. It has one value in all keys,
    // so it can't decide an if.
    return (key->exponent == 3U) || (key->exponent == 65537U);
}
