/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright (c) 2026, RetroTV
 */

#include "base64.h"

/* Base64 문자 테이블 */
static const char ENCODE_TABLE[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/* Base64 문자 -> 6비트 값, 올바르지 않은 문자는 -1 */
static int decode_char(unsigned char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;

    return -1;
}

int base64_encode(
    const unsigned char *in,
    size_t in_len,
    char *out,
    size_t out_size,
    size_t *out_len
) {
    if (out_len == NULL || (in == NULL && in_len > 0)) {
        return BASE64_ERR_NULL_ARG;
    }

    /* 3바이트마다 4문자. 오버플로를 피하기 위해 나눗셈을 먼저 한다. */
    if (in_len / 3 >= ((size_t)-1) / 4) {
        return BASE64_ERR_BUFFER_SMALL;
    }
    size_t enc_len = (in_len + 2) / 3 * 4;

    if (out == NULL || out_size < enc_len + 1) {
        *out_len = enc_len + 1;
        return out == NULL ? BASE64_OK : BASE64_ERR_BUFFER_SMALL;
    }

    size_t i = 0;
    size_t o = 0;
    for (; i + 2 < in_len; i += 3) {
        unsigned long v = ((unsigned long)in[i] << 16) |
                          ((unsigned long)in[i + 1] << 8) |
                          in[i + 2];
        out[o++] = ENCODE_TABLE[(v >> 18) & 0x3F];
        out[o++] = ENCODE_TABLE[(v >> 12) & 0x3F];
        out[o++] = ENCODE_TABLE[(v >> 6) & 0x3F];
        out[o++] = ENCODE_TABLE[v & 0x3F];
    }

    size_t rest = in_len - i;
    if (rest == 1) {
        unsigned long v = (unsigned long)in[i] << 16;
        out[o++] = ENCODE_TABLE[(v >> 18) & 0x3F];
        out[o++] = ENCODE_TABLE[(v >> 12) & 0x3F];
        out[o++] = '=';
        out[o++] = '=';
    } else if (rest == 2) {
        unsigned long v = ((unsigned long)in[i] << 16) |
                          ((unsigned long)in[i + 1] << 8);
        out[o++] = ENCODE_TABLE[(v >> 18) & 0x3F];
        out[o++] = ENCODE_TABLE[(v >> 12) & 0x3F];
        out[o++] = ENCODE_TABLE[(v >> 6) & 0x3F];
        out[o++] = '=';
    }

    out[o] = '\0';
    *out_len = o;
    return BASE64_OK;
}

int base64_decode(
    const char *in,
    size_t in_len,
    unsigned char *out,
    size_t out_size,
    size_t *out_len
) {
    if (out_len == NULL || (in == NULL && in_len > 0)) {
        return BASE64_ERR_NULL_ARG;
    }
    
    if (in_len % 4 != 0) {
        return BASE64_ERR_INVALID_INPUT;
    }

    size_t pad = 0;
    if (in_len > 0 && in[in_len - 1] == '=') pad++;
    if (in_len > 1 && in[in_len - 2] == '=') pad++;
    size_t dec_len = in_len / 4 * 3 - pad;

    /* 버퍼에 쓰기 전에 입력 전체를 먼저 검사한다 */
    for (size_t i = 0; i < in_len; i++) {
        unsigned char c = (unsigned char)in[i];
        if (i >= in_len - pad) {
            if (c != '=') return BASE64_ERR_INVALID_INPUT;
        } else if (decode_char(c) < 0) {
            return BASE64_ERR_INVALID_INPUT;
        }
    }

    if (out == NULL || out_size < dec_len) {
        *out_len = dec_len;
        return out == NULL ? BASE64_OK : BASE64_ERR_BUFFER_SMALL;
    }

    size_t o = 0;
    for (size_t i = 0; i < in_len; i += 4) {
        int a = decode_char((unsigned char)in[i]);
        int b = decode_char((unsigned char)in[i + 1]);
        int c = in[i + 2] == '=' ? 0 : decode_char((unsigned char)in[i + 2]);
        int d = in[i + 3] == '=' ? 0 : decode_char((unsigned char)in[i + 3]);
        unsigned long v = ((unsigned long)a << 18) | ((unsigned long)b << 12) |
                          ((unsigned long)c << 6) | (unsigned long)d;

        out[o++] = (unsigned char)((v >> 16) & 0xFF);
        if (o < dec_len) out[o++] = (unsigned char)((v >> 8) & 0xFF);
        if (o < dec_len) out[o++] = (unsigned char)(v & 0xFF);
    }

    *out_len = o;
    return BASE64_OK;
}
