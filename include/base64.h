/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright (c) 2026, RetroTV
 */

#ifndef BASE64_H
#define BASE64_H

#include <stddef.h>

#include "base64_export.h"

/*
 * 라이브러리 버전 (Semantic Versioning)
 *
 * 버전을 올릴 때는 이 세 줄만 고친다. CMake 가 이 값을 읽어서 project() 버전,
 * 동적 라이브러리 버전(SOVERSION), find_package 버전에 그대로 사용한다.
 */
#define BASE64_VERSION_MAJOR 1
#define BASE64_VERSION_MINOR 1
#define BASE64_VERSION_PATCH 0

/* 비교용 숫자: 1.2.3 -> 10203 (예: #if BASE64_VERSION_NUMBER >= 10100) */
#define BASE64_VERSION_NUMBER \
    (BASE64_VERSION_MAJOR * 10000 + BASE64_VERSION_MINOR * 100 + BASE64_VERSION_PATCH)

/* 문자열: "1.2.3" */
#define BASE64_VERSION_STR_(x) #x
#define BASE64_VERSION_STR(x)  BASE64_VERSION_STR_(x)
#define BASE64_VERSION_STRING                    \
    BASE64_VERSION_STR(BASE64_VERSION_MAJOR) "." \
    BASE64_VERSION_STR(BASE64_VERSION_MINOR) "." \
    BASE64_VERSION_STR(BASE64_VERSION_PATCH)

#ifdef __cplusplus
extern "C" {
    #endif

    /* 반환 코드 */
    #define BASE64_OK                 0  /* 성공 */
    #define BASE64_ERR_NULL_ARG      -1  /* 필수 포인터 인자가 NULL */
    #define BASE64_ERR_BUFFER_SMALL  -2  /* 출력 버퍼가 부족함 (*out_len 에 필요한 크기가 들어감) */
    #define BASE64_ERR_INVALID_INPUT -3  /* 올바른 Base64 문자열이 아님 (디코딩 전용) */

    /*
    * 바이너리 데이터를 Base64 문자열로 인코딩한다.
    *
    * in       : 인코딩할 데이터 (in_len 이 0 이면 NULL 가능)
    * in_len   : 입력 데이터 길이 (바이트)
    * out      : 결과를 쓸 버퍼. 끝에 '\0' 을 붙인다.
    *            NULL 이면 아무것도 쓰지 않고 필요한 크기만 *out_len 에 알려준다.
    * out_size : out 버퍼 크기 (바이트, '\0' 포함)
    * out_len  : 결과 문자열 길이 ('\0' 제외). 버퍼 부족 시에는 필요한 버퍼 크기('\0' 포함).
    */
    BASE64_EXPORT int base64_encode(
        const unsigned char *in,
        size_t in_len,
        char *out,
        size_t out_size,
        size_t *out_len
    );

    /*
    * Base64 문자열을 바이너리 데이터로 디코딩한다.
    * 패딩('=')이 있는 표준 Base64 (RFC 4648) 만 허용하며, 공백·줄바꿈은 허용하지 않는다.
    *
    * in       : 디코딩할 Base64 문자열 (in_len 이 0 이면 NULL 가능)
    * in_len   : 입력 문자열 길이 ('\0' 제외)
    * out      : 결과를 쓸 버퍼. NULL 이면 필요한 크기만 *out_len 에 알려준다.
    * out_size : out 버퍼 크기 (바이트)
    * out_len  : 디코딩된 데이터 길이. 버퍼 부족 시에는 필요한 버퍼 크기.
    */
    BASE64_EXPORT int base64_decode(
        const char *in,
        size_t in_len,
        unsigned char *out,
        size_t out_size,
        size_t *out_len
    );

    /* ------------------------------------------------------------------------
    * 스트리밍 API
    *
    * 데이터를 여러 조각으로 나눠 넣어도 한 번에 처리한 것과 같은 결과가 나온다.
    * 처리하지 못한 나머지(인코딩은 0~2바이트, 디코딩은 0~3글자)는 state 에 보관했다가
    * 다음 호출에서 이어서 처리한다. 라이브러리 안에서 메모리를 할당하지 않는다.
    *
    *   인코딩: base64_stream_encode_init -> base64_stream_encode (여러 번) -> base64_stream_encode_final
    *   디코딩: base64_stream_decode_init -> base64_stream_decode (여러 번)
    *
    * 출력에는 '\0' 을 붙이지 않는다.
    * ------------------------------------------------------------------------ */

    /* init 의 flags */
    #define BASE64_FLAG_NONE            0
    #define BASE64_FLAG_SKIP_WHITESPACE 1  /* 디코딩: 공백, 탭, '\r', '\n' 을 무시 (줄바꿈된 MIME / PEM 입력용) */

    /* out 버퍼에 필요한 최소 크기 (srclen 은 그 호출에 넘기는 길이) */
    #define BASE64_STREAM_ENCODE_SIZE(srclen)  (((srclen) + 2) / 3 * 4)  /* base64_stream_encode */
    #define BASE64_STREAM_ENCODE_FINAL_SIZE    4                         /* base64_stream_encode_final */
    #define BASE64_STREAM_DECODE_SIZE(srclen)  ((srclen) / 4 * 3 + 3)    /* base64_stream_decode */

    /*
    * 스트리밍 상태. 스택이나 구조체 안에 두고 쓰면 되며, 필드는 직접 바꾸지 않는다.
    * reserved 는 나중에 필드를 추가해도 구조체 크기(ABI)가 바뀌지 않도록 비워 둔 공간이다.
    */
    struct base64_state {
        int           flags;
        int           phase;        /* 내부용: 디코딩 진행 상태 (패딩, 오류 등) */
        unsigned int  bytes;        /* carry 에 들어 있는 바이트(인코딩) / 글자(디코딩) 수 */
        unsigned char carry[4];
        unsigned char reserved[16];
    };

    /*
    * 인코딩 상태를 초기화한다.
    * flags : 지금은 인코딩용 플래그가 없으므로 BASE64_FLAG_NONE(0) 을 넘긴다.
    */
    BASE64_EXPORT void base64_stream_encode_init(
        struct base64_state *state,
        int flags
    );

    /*
    * src 를 이어서 인코딩한다. 3바이트 단위로 끊어지지 않은 나머지는 state 에 보관한다.
    *
    * src    : 인코딩할 데이터 (srclen 이 0 이면 NULL 가능)
    * out    : 결과를 쓸 버퍼. 최소 BASE64_STREAM_ENCODE_SIZE(srclen) 바이트
    * outlen : 이번 호출에서 out 에 쓴 글자 수
    *
    * state, out, outlen 중 하나라도 NULL 이면 아무것도 하지 않는다 (*outlen 은 0).
    */
    BASE64_EXPORT void base64_stream_encode(
        struct base64_state *state,
        const char *src,
        size_t srclen,
        char *out,
        size_t *outlen
    );

    /*
    * 남은 0~2바이트를 인코딩하고 '=' 패딩을 붙여 스트림을 마친다.
    *
    * out    : 최소 BASE64_STREAM_ENCODE_FINAL_SIZE(4) 바이트
    * outlen : out 에 쓴 글자 수 (0 또는 4)
    *
    * 끝나면 state 는 비워진다. 새 스트림은 base64_stream_encode_init 부터 다시 시작한다.
    */
    BASE64_EXPORT void base64_stream_encode_final(
        struct base64_state *state,
        char *out,
        size_t *outlen
    );

    /*
    * 디코딩 상태를 초기화한다.
    * flags : BASE64_FLAG_NONE 또는 BASE64_FLAG_SKIP_WHITESPACE
    */
    BASE64_EXPORT void base64_stream_decode_init(
        struct base64_state *state,
        int flags
    );

    /*
    * src 를 이어서 디코딩한다. 4글자 단위로 끊어지지 않은 나머지는 state 에 보관한다.
    * '=' 패딩은 조각 경계에 걸려도 된다 (예: "Zg=" 다음 호출에 "=").
    *
    * src    : 디코딩할 Base64 문자열 (srclen 이 0 이면 NULL 가능)
    * out    : 결과를 쓸 버퍼. 최소 BASE64_STREAM_DECODE_SIZE(srclen) 바이트
    * outlen : 이번 호출에서 out 에 쓴 바이트 수
    *
    * 반환값
    *   BASE64_OK                : 성공
    *   BASE64_ERR_INVALID_INPUT : 잘못된 문자, 잘못된 위치의 '=', 패딩 뒤에 데이터가 더 있음.
    *                              오류 직전까지 디코딩한 바이트는 out 에 쓰고 *outlen 에 그 길이가 들어간다.
    *                              한 번 오류가 나면 init 하기 전까지 계속 이 값을 돌려준다.
    *   BASE64_ERR_NULL_ARG      : state, out, outlen 이 NULL 이거나 srclen > 0 인데 src 가 NULL
    *
    * 입력이 모두 끝났을 때 state->bytes 가 0 이 아니면 마지막 4글자 블록이 덜 들어온 것이다.
    */
    BASE64_EXPORT int base64_stream_decode(
        struct base64_state *state,
        const char *src,
        size_t srclen,
        char *out,
        size_t *outlen
    );

    #ifdef __cplusplus
}
#endif

#endif // BASE64_H
