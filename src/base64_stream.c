/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright (c) 2026, RetroTV
 */

#include <string.h>

#include "base64.h"
#include "base64_internal.h"

/* struct base64_state.phase 값 (디코딩) */
enum {
    PHASE_DATA = 0,  /* 일반 데이터를 받는 중 */
    PHASE_WANT_PAD,  /* "xx=" 까지 받았고, 두 번째 '=' 를 기다리는 중 */
    PHASE_DONE,      /* 패딩으로 스트림이 끝났음. 이후에는 (허용된) 공백만 올 수 있음 */
    PHASE_ERROR      /* 잘못된 입력을 받았음. init 전까지 계속 오류 */
};

/* 3바이트 -> 4글자 */
static void encode_block(const unsigned char in[3], char *out) {
    unsigned long v = ((unsigned long)in[0] << 16) |
                      ((unsigned long)in[1] << 8) |
                      in[2];
    out[0] = BASE64_ENCODE_TABLE[(v >> 18) & 0x3F];
    out[1] = BASE64_ENCODE_TABLE[(v >> 12) & 0x3F];
    out[2] = BASE64_ENCODE_TABLE[(v >> 6) & 0x3F];
    out[3] = BASE64_ENCODE_TABLE[v & 0x3F];
}

static int is_whitespace(unsigned char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

/* ------------------------------------------------------------------------
 * 인코딩
 * ------------------------------------------------------------------------ */

void base64_stream_encode_init(struct base64_state *state, int flags) {
    if (state == NULL) {
        return;
    }
    memset(state, 0, sizeof(*state));
    state->flags = flags;
}

void base64_stream_encode(
    struct base64_state *state,
    const char *src,
    size_t srclen,
    char *out,
    size_t *outlen
) {
    if (outlen != NULL) {
        *outlen = 0;
    }
    if (state == NULL || out == NULL || outlen == NULL || (src == NULL && srclen > 0)) {
        return;
    }

    const unsigned char *s = (const unsigned char *)src;
    size_t i = 0;
    size_t o = 0;

    /* 지난번에 남은 바이트가 있으면 먼저 3바이트를 채운다 */
    if (state->bytes > 0) {
        while (state->bytes < 3 && i < srclen) {
            state->carry[state->bytes++] = s[i++];
        }
        if (state->bytes < 3) {
            return;  /* 아직도 3바이트가 안 됨 */
        }
        encode_block(state->carry, out + o);
        o += 4;
        state->bytes = 0;
    }

    for (; srclen - i >= 3; i += 3) {
        encode_block(s + i, out + o);
        o += 4;
    }

    /* 남은 0~2바이트는 다음 호출이나 final 에서 처리 */
    while (i < srclen) {
        state->carry[state->bytes++] = s[i++];
    }

    *outlen = o;
}

void base64_stream_encode_final(struct base64_state *state, char *out, size_t *outlen) {
    if (outlen != NULL) {
        *outlen = 0;
    }
    if (state == NULL || out == NULL || outlen == NULL) {
        return;
    }

    if (state->bytes == 1) {
        unsigned long v = (unsigned long)state->carry[0] << 16;
        out[0] = BASE64_ENCODE_TABLE[(v >> 18) & 0x3F];
        out[1] = BASE64_ENCODE_TABLE[(v >> 12) & 0x3F];
        out[2] = '=';
        out[3] = '=';
        *outlen = 4;
    } else if (state->bytes == 2) {
        unsigned long v = ((unsigned long)state->carry[0] << 16) |
                          ((unsigned long)state->carry[1] << 8);
        out[0] = BASE64_ENCODE_TABLE[(v >> 18) & 0x3F];
        out[1] = BASE64_ENCODE_TABLE[(v >> 12) & 0x3F];
        out[2] = BASE64_ENCODE_TABLE[(v >> 6) & 0x3F];
        out[3] = '=';
        *outlen = 4;
    }

    int flags = state->flags;
    memset(state, 0, sizeof(*state));
    state->flags = flags;
}

/* ------------------------------------------------------------------------
 * 디코딩
 *   carry[] 에는 글자가 아니라 이미 변환한 6비트 값을 넣어 둔다.
 *   bytes 는 현재 4글자 블록에서 받은 글자 수이고, '=' 도 센다.
 *   그래서 입력이 끝났을 때 bytes != 0 이면 블록이 덜 들어온 것이다.
 * ------------------------------------------------------------------------ */

void base64_stream_decode_init(struct base64_state *state, int flags) {
    if (state == NULL) {
        return;
    }
    memset(state, 0, sizeof(*state));
    state->flags = flags;
    state->phase = PHASE_DATA;
}

int base64_stream_decode(
    struct base64_state *state,
    const char *src,
    size_t srclen,
    char *out,
    size_t *outlen
) {
    if (outlen != NULL) {
        *outlen = 0;
    }
    if (state == NULL || out == NULL || outlen == NULL || (src == NULL && srclen > 0)) {
        return BASE64_ERR_NULL_ARG;
    }
    if (state->phase == PHASE_ERROR) {
        return BASE64_ERR_INVALID_INPUT;
    }

    const unsigned char *s = (const unsigned char *)src;
    unsigned char *d = (unsigned char *)out;
    unsigned char *q = state->carry;
    int skip_ws = (state->flags & BASE64_FLAG_SKIP_WHITESPACE) != 0;
    size_t o = 0;

    for (size_t i = 0; i < srclen; i++) {
        unsigned char c = s[i];

        if (skip_ws && is_whitespace(c)) {
            continue;
        }

        switch (state->phase) {
        case PHASE_DONE:
            goto invalid;  /* 패딩 뒤에 데이터가 더 있음 */

        case PHASE_WANT_PAD:
            if (c != '=') {
                goto invalid;
            }
            state->bytes = 0;
            state->phase = PHASE_DONE;
            continue;

        default:
            break;
        }

        if (c == '=') {
            if (state->bytes == 2) {         /* "xx=" -> 1바이트, '=' 하나 더 필요 */
                d[o++] = (unsigned char)((q[0] << 2) | (q[1] >> 4));
                state->bytes = 3;
                state->phase = PHASE_WANT_PAD;
            } else if (state->bytes == 3) {  /* "xxx=" -> 2바이트 */
                d[o++] = (unsigned char)((q[0] << 2) | (q[1] >> 4));
                d[o++] = (unsigned char)(((q[1] & 0x0F) << 4) | (q[2] >> 2));
                state->bytes = 0;
                state->phase = PHASE_DONE;
            } else {                         /* 블록의 첫째·둘째 자리에는 '=' 가 올 수 없음 */
                goto invalid;
            }
            continue;
        }

        int v = base64_decode_char(c);
        if (v < 0) {
            goto invalid;
        }

        q[state->bytes++] = (unsigned char)v;
        if (state->bytes == 4) {
            d[o++] = (unsigned char)((q[0] << 2) | (q[1] >> 4));
            d[o++] = (unsigned char)(((q[1] & 0x0F) << 4) | (q[2] >> 2));
            d[o++] = (unsigned char)(((q[2] & 0x03) << 6) | q[3]);
            state->bytes = 0;
        }
    }

    *outlen = o;
    return BASE64_OK;

invalid:
    state->phase = PHASE_ERROR;
    *outlen = o;
    return BASE64_ERR_INVALID_INPUT;
}
