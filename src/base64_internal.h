/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright (c) 2026, RetroTV
 */

/* 라이브러리 내부에서만 쓰는 공용 정의. 설치하지 않는다. */

#ifndef BASE64_INTERNAL_H
#define BASE64_INTERNAL_H

/* Base64 문자 테이블 */
static const char BASE64_ENCODE_TABLE[] =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/* Base64 문자 -> 6비트 값, 올바르지 않은 문자는 -1 */
static inline int base64_decode_char(unsigned char c) {
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '+') return 62;
    if (c == '/') return 63;

    return -1;
}

#endif /* BASE64_INTERNAL_H */
