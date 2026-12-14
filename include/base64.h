#ifndef BASE64_H
#define BASE64_H

#include <stddef.h>

#include "base64_export.h"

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
BASE64_EXPORT int base64_encode(const unsigned char *in, size_t in_len,
                                char *out, size_t out_size, size_t *out_len);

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
BASE64_EXPORT int base64_decode(const char *in, size_t in_len,
                                unsigned char *out, size_t out_size, size_t *out_len);

#ifdef __cplusplus
}
#endif

#endif // BASE64_H
