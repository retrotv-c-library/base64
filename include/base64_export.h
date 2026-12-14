/*
 * SPDX-License-Identifier: BSD-2-Clause
 * Copyright (c) 2026, RetroTV
 */

#ifndef BASE64_EXPORT_H
#define BASE64_EXPORT_H

/*
 * 공개 함수에 붙이는 심볼 내보내기 매크로.
 *
 * - 정적 라이브러리로 쓸 때는 BASE64_STATIC_DEFINE 을 정의한다.
 *   CMake(base64::base64 타겟)로 연결하면 자동으로 정의된다.
 * - 동적 라이브러리를 빌드할 때는 CMake 가 base64_EXPORTS 를 자동으로 정의한다.
 *
 * 정적 / 동적 빌드 모두 이 같은 파일을 쓰므로, 두 라이브러리를 같은 경로에 설치해도 된다.
 */
#if defined(BASE64_STATIC_DEFINE)
#  define BASE64_EXPORT
#elif defined(_WIN32) || defined(__CYGWIN__)
#  if defined(base64_EXPORTS)
#    define BASE64_EXPORT __declspec(dllexport)
#  else
#    define BASE64_EXPORT __declspec(dllimport)
#  endif
#elif defined(__GNUC__) && __GNUC__ >= 4
#  define BASE64_EXPORT __attribute__((visibility("default")))
#else
#  define BASE64_EXPORT
#endif

#endif /* BASE64_EXPORT_H */
