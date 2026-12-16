# base64

[![CI](https://github.com/retrotv-c-library/base64/actions/workflows/ci.yml/badge.svg)](https://github.com/retrotv-c-library/base64/actions/workflows/ci.yml)
[![codecov](https://codecov.io/gh/retrotv-c-library/base64/branch/main/graph/badge.svg)](https://codecov.io/gh/retrotv-c-library/base64)
[![License: BSD-2-Clause](https://img.shields.io/badge/License-BSD_2--Clause-blue.svg)](LICENSE)

C17로 작성된 Base64 인코딩/디코딩 라이브러리입니다.
표준 C만 사용하므로 Linux, macOS, Windows에서 같은 코드로 빌드되며, 정적 라이브러리와 동적 라이브러리 중 하나를 골라 만들 수 있습니다.

- 표준 Base64 (RFC 4648, `+` `/` 문자와 `=` 패딩)
- 결과 버퍼를 호출하는 쪽에서 준비하는 방식이라 라이브러리 안에서 메모리를 할당하지 않음
- 필요한 버퍼 크기를 미리 알아내는 기능 제공

## 빠른 시작 (CMake FetchContent)

CMake 프로젝트라면 설치 없이 아래 몇 줄로 바로 가져다 쓸 수 있습니다.

```cmake
include(FetchContent)
FetchContent_Declare(
    base64
    GIT_REPOSITORY https://github.com/retrotv-c-library/base64.git
    GIT_TAG        v1.1.0
)
FetchContent_MakeAvailable(base64)

target_link_libraries(my_app PRIVATE base64::base64)
```

- 기본은 정적 라이브러리입니다. 동적 라이브러리로 쓰려면 `FetchContent_MakeAvailable` 앞에 `set(BASE64_BUILD_SHARED ON)`을 넣거나, 프로젝트 전체에 `BUILD_SHARED_LIBS=ON`을 주면 됩니다.
- 이렇게 가져오면 base64의 테스트는 빌드되지 않고, `install` 규칙도 만들어지지 않습니다.
- 헤더 경로와 정적 라이브러리용 정의(`BASE64_STATIC_DEFINE`)는 `base64::base64`에 연결하면 자동으로 설정됩니다.

시스템에 이미 설치된 base64가 있으면 그걸 쓰고, 없을 때만 내려받게 할 수도 있습니다.

```cmake
FetchContent_Declare(
    base64
    GIT_REPOSITORY https://github.com/retrotv-c-library/base64.git
    GIT_TAG        v1.1.0
    FIND_PACKAGE_ARGS 1.0    # CMake 3.24 이상
)
FetchContent_MakeAvailable(base64)
```

## 요구 사항

- CMake 3.24 이상
- C17을 지원하는 컴파일러: GCC, Clang, MSVC(Visual Studio 2019 16.8 이상)

## 빌드

### 기본 빌드 (정적 라이브러리)

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

빌드가 끝나면 `build/` 폴더에 다음 파일이 생깁니다. Visual Studio처럼 여러 빌드 설정을 쓰는 생성기에서는 `build/Release/`에 생깁니다.

| OS | 라이브러리 | 테스트 프로그램 |
|---|---|---|
| Linux / macOS | `libbase64.a` | `test_app` |
| Windows (MSVC) | `base64_static.lib` | `test_app.exe` |

Windows MSVC에서 정적 라이브러리 이름이 `base64_static.lib`인 이유는, 동적 라이브러리의 임포트 라이브러리 `base64.lib`와 이름이 겹치지 않게 하기 위해서입니다.

### 동적 라이브러리로 빌드

```bash
cmake -S . -B build -DBASE64_BUILD_SHARED=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

| OS | 결과물 |
|---|---|
| Linux | `libbase64.so` → `libbase64.so.1` → `libbase64.so.1.0.0` |
| macOS | `libbase64.dylib` → `libbase64.1.dylib` → `libbase64.1.0.0.dylib` |
| Windows (MSVC) | `base64.dll` + `base64.lib` (임포트 라이브러리) |

동적 라이브러리에는 버전이 붙습니다. 실행 파일은 큰 버전 번호만 붙은 이름(`libbase64.so.1`)을 찾기 때문에, 1.x 버전끼리는 라이브러리만 바꿔 끼워도 다시 빌드할 필요가 없습니다.

> 같은 `build/` 폴더에서 정적/동적 빌드를 바꿀 때는 `-DBASE64_BUILD_SHARED=ON` 또는 `OFF`를 다시 지정해야 합니다. CMake는 이전에 준 값을 캐시에 기억하기 때문입니다.

### CMake 옵션

다른 프로젝트 안에서 빌드될 때 이름이 겹치지 않도록 모든 옵션에 `BASE64_`가 붙어 있습니다.

| 옵션 | 기본값 | 설명 |
|---|---|---|
| `BASE64_BUILD_SHARED` | `BUILD_SHARED_LIBS` 값 (없으면 `OFF`) | `ON`이면 동적 라이브러리, `OFF`이면 정적 라이브러리로 빌드 |
| `BASE64_BUILD_TESTS` | 직접 빌드하면 `ON`, 다른 프로젝트에 포함되면 `OFF` | 테스트 프로그램(`test_app`) 빌드 |
| `BASE64_INSTALL` | 직접 빌드하면 `ON`, 다른 프로젝트에 포함되면 `OFF` | `cmake --install` 규칙 생성 |
| `BASE64_ENABLE_COVERAGE` | `OFF` | 테스트 커버리지 측정 코드를 넣어 빌드 (GCC / Clang 전용) |

## 미리 빌드된 패키지

[Releases](https://github.com/retrotv-c-library/base64/releases) 페이지에서 플랫폼별 압축 파일을 받을 수 있습니다. 압축 파일 하나에 정적과 동적 라이브러리가 모두 들어 있습니다.

| 파일 | 대상 |
|---|---|
| `base64-<버전>-linux-gnu-x86_64.tar.gz` | Linux x86_64, glibc (Ubuntu 24.04에서 빌드) |
| `base64-<버전>-linux-gnu-arm64.tar.gz` | Linux ARM64, glibc (Ubuntu 24.04에서 빌드) |
| `base64-<버전>-linux-musl-x86_64.tar.gz` | Linux x86_64, musl libc (Alpine Linux 등) |
| `base64-<버전>-linux-musl-arm64.tar.gz` | Linux ARM64, musl libc (Alpine Linux 등) |
| `base64-<버전>-macos-x86_64.tar.gz` | macOS 11 이상, Intel |
| `base64-<버전>-macos-arm64.tar.gz` | macOS 11 이상, Apple Silicon |
| `base64-<버전>-windows-x86_64-msvc.zip` | Windows x86_64, Visual Studio(MSVC) |
| `base64-<버전>-windows-arm64-msvc.zip` | Windows ARM64, Visual Studio(MSVC) |
| `SHA256SUMS.txt` | 파일 무결성 확인용 체크섬 |

압축을 푼 폴더 구성은 아래 [설치](#설치)에서 설명하는 구성과 같습니다. 그 폴더를 `CMAKE_PREFIX_PATH`에 넣으면 `find_package`로 바로 쓸 수 있습니다.

```bash
sha256sum -c SHA256SUMS.txt --ignore-missing    # macOS 는 shasum -a 256 -c
tar xzf base64-1.0.0-linux-gnu-x86_64.tar.gz
cmake -S . -B build -DCMAKE_PREFIX_PATH=$PWD/base64-1.0.0-linux-gnu-x86_64
```

Windows 패키지는 Release 설정으로 빌드한 것입니다. Debug 빌드 프로그램에 링크하면 MSVC 런타임이 맞지 않을 수 있으니, Debug로 쓰려면 FetchContent로 소스를 받아 함께 빌드하세요.

## 설치

```bash
cmake --install build --prefix /원하는/경로
```

정적과 동적 라이브러리를 **같은 경로에 둘 다 설치**할 수도 있습니다. 각각 빌드한 뒤 같은 `--prefix`로 설치하면 됩니다.

```bash
for shared in OFF ON; do
  cmake -S . -B build-$shared -DBASE64_BUILD_SHARED=$shared -DCMAKE_BUILD_TYPE=Release
  cmake --build build-$shared --config Release
  cmake --install build-$shared --config Release --prefix /원하는/경로
done
```

설치되는 파일은 다음과 같습니다.

```
<prefix>/
├── include/
│   ├── base64.h
│   └── base64_export.h
└── lib/
    ├── libbase64.a, libbase64.so* (또는 .dylib, Windows는 .lib / bin/*.dll)
    └── cmake/base64/            # find_package 용 설정 파일
```

### find_package로 사용하기

설치한 경로를 `CMAKE_PREFIX_PATH`에 넣고 다음과 같이 씁니다.

```cmake
find_package(base64 1.0 REQUIRED)                     # 자동 선택
find_package(base64 1.0 REQUIRED COMPONENTS static)   # 정적
find_package(base64 1.0 REQUIRED COMPONENTS shared)   # 동적

target_link_libraries(my_app PRIVATE base64::base64)
```

컴포넌트를 지정하지 않으면 다음 순서로 고릅니다.

1. `BASE64_SHARED_LIBS` 변수가 있으면 그 값 (`ON`이면 동적)
2. 없으면 `BUILD_SHARED_LIBS` 값
3. 고른 쪽이 설치되어 있지 않으면 설치된 다른 쪽

1.x 버전끼리는 호환되는 것으로 취급합니다 (`find_package(base64 1.0)`은 1.0 이상 2.0 미만을 찾습니다).

### CMake 없이 사용하기

`include/` 경로를 추가하고 라이브러리를 직접 링크합니다. **정적 라이브러리를 쓸 때는 `BASE64_STATIC_DEFINE`을 정의해야 합니다.** 정의하지 않으면 Windows에서 DLL 함수로 취급되어 링크 문제가 생길 수 있습니다.

```bash
# 정적
cc -DBASE64_STATIC_DEFINE -I<prefix>/include main.c <prefix>/lib/libbase64.a -o my_app

# 동적
cc -I<prefix>/include main.c -L<prefix>/lib -lbase64 -o my_app
```

## 테스트

```bash
ctest --test-dir build -C Release --output-on-failure
```

테스트 프로그램을 직접 실행해도 됩니다. 실패한 항목이 있으면 종료 코드가 1입니다.

```bash
./build/test_app
```

## 테스트 커버리지

[gcovr](https://gcovr.com)이 필요합니다. `pip install gcovr` 또는 `pipx install gcovr`로 설치합니다.

```bash
cmake -S . -B build-cov -DBASE64_ENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-cov
ctest --test-dir build-cov

# 터미널에 요약 출력
gcovr -r . --filter src/

# 줄별 HTML 리포트
gcovr -r . --filter src/ --html-details build-cov/coverage.html
```

macOS의 Apple Clang으로 빌드했다면 gcovr 명령에 `--gcov-executable "xcrun llvm-cov gcov"`를 추가해야 합니다.

CI에서는 GitHub Actions가 push와 PR마다 다음을 확인합니다.

- Linux(glibc / musl) / macOS / Windows, x86_64 / ARM64에서 정적·동적 빌드와 테스트
- 정적·동적을 한 경로에 설치한 뒤 `find_package`와 `FetchContent`로 가져다 쓰기 ([test/consumer/](test/consumer/))
- 테스트 커버리지 측정과 Codecov 업로드

설정은 [.github/workflows/ci.yml](.github/workflows/ci.yml)과 [codecov.yml](codecov.yml)에 있습니다.

## 사용법

### API

```c
#include "base64.h"

int base64_encode(
    const unsigned char *in,
    size_t in_len,
    char *out,
    size_t out_size,
    size_t *out_len
);

int base64_decode(
    const char *in,
    size_t in_len,
    unsigned char *out,
    size_t out_size,
    size_t *out_len
);
```

| 인자 | 설명 |
|---|---|
| `in`, `in_len` | 입력 데이터와 길이 |
| `out`, `out_size` | 결과를 쓸 버퍼와 그 크기. `out`이 `NULL`이면 아무것도 쓰지 않고 필요한 크기만 `*out_len`에 알려줌 |
| `out_len` | 결과 길이. 버퍼가 부족하면 필요한 버퍼 크기가 들어감 |

- `base64_encode`는 결과 끝에 `'\0'`을 붙입니다. 따라서 `out_size`는 `'\0'`까지 포함한 크기여야 하고, `*out_len`에는 `'\0'`을 뺀 문자열 길이가 들어갑니다.
- `base64_decode`는 공백, 줄바꿈, URL-safe 문자(`-`, `_`)를 허용하지 않습니다.

| 반환값 | 의미 |
|---|---|
| `BASE64_OK` (0) | 성공 |
| `BASE64_ERR_NULL_ARG` (-1) | 필요한 포인터 인자가 `NULL`임 |
| `BASE64_ERR_BUFFER_SMALL` (-2) | 출력 버퍼가 작음. `*out_len`에 필요한 크기가 들어감 |
| `BASE64_ERR_INVALID_INPUT` (-3) | 올바른 Base64 문자열이 아님 (디코딩만 해당) |

### 예제

```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "base64.h"

int main(void) {
    const char *text = "Hello, World!";
    size_t need, len;

    /* 1. 필요한 버퍼 크기를 알아낸 뒤 인코딩 */
    base64_encode((const unsigned char *)text, strlen(text), NULL, 0, &need);
    char *encoded = malloc(need);
    if (base64_encode((const unsigned char *)text, strlen(text),
                      encoded, need, &len) != BASE64_OK) {
        return 1;
    }
    printf("%s\n", encoded);  /* SGVsbG8sIFdvcmxkIQ== */

    /* 2. 디코딩 */
    unsigned char decoded[64];
    if (base64_decode(encoded, len, decoded, sizeof(decoded), &len) != BASE64_OK) {
        free(encoded);
        return 1;
    }
    printf("%.*s\n", (int)len, decoded);  /* Hello, World! */

    free(encoded);
    return 0;
}
```

### 스트리밍 (파일, 소켓처럼 데이터가 나눠서 들어올 때)

데이터를 한 번에 메모리에 올릴 수 없거나 조각으로 받을 때는 스트리밍 API를 씁니다. 몇 바이트씩 넣든 한 번에 처리한 것과 결과가 같고, 처리하지 못한 나머지는 `struct base64_state`가 보관합니다.

| 함수 | 하는 일 |
|---|---|
| `base64_stream_encode_init(&st, flags)` | 인코딩 시작 (`flags`는 `BASE64_FLAG_NONE`) |
| `base64_stream_encode(&st, src, srclen, out, &outlen)` | 들어온 만큼 인코딩. 3바이트로 안 나눠지는 나머지는 보관 |
| `base64_stream_encode_final(&st, out, &outlen)` | 남은 바이트와 `=` 패딩을 써서 마무리 |
| `base64_stream_decode_init(&st, flags)` | 디코딩 시작. 줄바꿈된 입력이면 `BASE64_FLAG_SKIP_WHITESPACE` |
| `base64_stream_decode(&st, src, srclen, out, &outlen)` | 들어온 만큼 디코딩. 성공하면 `BASE64_OK`, 잘못된 입력이면 `BASE64_ERR_INVALID_INPUT` |

`out` 버퍼는 호출마다 다음 크기 이상이어야 합니다. 스트리밍 함수는 결과 끝에 `'\0'`을 붙이지 않습니다.

| 함수 | `out` 최소 크기 |
|---|---|
| `base64_stream_encode` | `BASE64_STREAM_ENCODE_SIZE(srclen)` |
| `base64_stream_encode_final` | `BASE64_STREAM_ENCODE_FINAL_SIZE` (4) |
| `base64_stream_decode` | `BASE64_STREAM_DECODE_SIZE(srclen)` |

```c
#include <stdio.h>

#include "base64.h"

/* in 을 읽어서 Base64 로 out 에 쓴다 */
int encode_file(FILE *in, FILE *out) {
    struct base64_state st;
    char buf[4096];
    char enc[BASE64_STREAM_ENCODE_SIZE(sizeof buf)];
    size_t n;
    size_t len;

    base64_stream_encode_init(&st, BASE64_FLAG_NONE);
    while ((n = fread(buf, 1, sizeof buf, in)) > 0) {
        base64_stream_encode(&st, buf, n, enc, &len);
        fwrite(enc, 1, len, out);
    }
    base64_stream_encode_final(&st, enc, &len);
    fwrite(enc, 1, len, out);
    return ferror(in) ? -1 : 0;
}

/* 줄바꿈이 섞인 Base64 를 읽어서 원래 데이터로 out 에 쓴다 */
int decode_file(FILE *in, FILE *out) {
    struct base64_state st;
    char buf[4096];
    char dec[BASE64_STREAM_DECODE_SIZE(sizeof buf)];
    size_t n;
    size_t len;

    base64_stream_decode_init(&st, BASE64_FLAG_SKIP_WHITESPACE);
    while ((n = fread(buf, 1, sizeof buf, in)) > 0) {
        if (base64_stream_decode(&st, buf, n, dec, &len) != BASE64_OK) {
            return -1;                       /* 잘못된 입력 */
        }
        fwrite(dec, 1, len, out);
    }
    if (ferror(in) || st.bytes != 0) {
        return -1;                           /* 읽기 오류, 또는 마지막 블록이 덜 들어옴 */
    }
    return 0;
}
```

디코딩에는 `final` 함수가 없습니다. 입력이 끝난 뒤 **`st.bytes`가 0이 아니면** 마지막 4글자 블록이 덜 들어온 것이니(예: `Zm9`, `Zg=`) 잘린 입력으로 처리하세요.

### git submodule로 사용하기

저장소를 하위 폴더(예: `external/base64`)에 넣었다면 `add_subdirectory`로 연결합니다. FetchContent와 마찬가지로 테스트와 설치 규칙은 만들어지지 않습니다.

```cmake
add_subdirectory(external/base64)
target_link_libraries(my_app PRIVATE base64::base64)
```

### 코드에서 버전 확인하기

`base64.h`에 버전 매크로가 있습니다.

| 매크로 | 1.2.3일 때 값 |
|---|---|
| `BASE64_VERSION_MAJOR` / `MINOR` / `PATCH` | `1` / `2` / `3` |
| `BASE64_VERSION_NUMBER` | `10203` |
| `BASE64_VERSION_STRING` | `"1.2.3"` |

```c
#if BASE64_VERSION_NUMBER >= 10100
    /* 1.1.0 이상에서만 쓸 수 있는 기능 */
#endif
```

## 버전 관리와 릴리스

버전은 [Semantic Versioning](https://semver.org/lang/ko/)을 따릅니다.

| 바뀐 내용 | 올릴 숫자 |
|---|---|
| 버그 수정만 | 패치 (1.0.0 → 1.0.1) |
| 함수 추가 (기존 함수는 그대로) | 마이너 (1.0.0 → 1.1.0) |
| 기존 함수의 인자·반환값·동작 변경, 삭제, 오류 코드 값 변경 | 메이저 (1.x → 2.0.0) |

버전은 **`include/base64.h`의 `BASE64_VERSION_MAJOR` / `MINOR` / `PATCH` 한 곳에서만** 관리합니다. CMake가 이 값을 읽어서 `project()` 버전, 동적 라이브러리 버전(`libbase64.so.1`), `find_package` 버전에 그대로 씁니다.

### 릴리스 순서

1. `include/base64.h`의 버전 세 줄을 고칩니다.
2. README의 `GIT_TAG`를 새 버전으로 바꿉니다. 메이저가 바뀌었다면 `find_package(base64 1.0 ...)`과 `FIND_PACKAGE_ARGS` 예시의 버전도 바꿉니다.
3. 태그를 만들기 전에 로컬에서 버전을 확인합니다.
   ```bash
   scripts/check-version.sh v1.1.0
   ```
4. 커밋하고 push한 뒤, `main`의 CI가 통과하면 태그를 만들어 push합니다.
   ```bash
   git tag v1.1.0
   git push origin v1.1.0
   ```

태그를 push하면 [Release 워크플로](.github/workflows/release.yml)가 자동으로 실행됩니다.

| 단계 | 하는 일 | 실패하면 |
|---|---|---|
| `version` | 태그와 `base64.h` 버전이 같은지, README의 `GIT_TAG`가 새 태그인지 확인 | 여기서 중단 |
| `ci` | CI와 같은 검사(여러 OS 테스트, `find_package` / FetchContent)를 태그의 소스로 실행 | 여기서 중단 |
| `build` | 플랫폼별로 정적 + 동적 라이브러리를 한 폴더에 설치하고, `find_package`로 써 본 뒤 압축 | 여기서 중단 |
| `publish` | GitHub Releases에 릴리스를 만들고 압축 파일과 `SHA256SUMS.txt`를 올림 | |

앞 단계가 하나라도 실패하면 Release는 만들어지지 않습니다.

### 이미 있는 태그로 릴리스 만들기 / 다시 만들기

GitHub 저장소의 **Actions → Release → Run workflow**에서 태그 이름(예: `v1.0.0`)을 넣고 실행합니다. 같은 태그의 릴리스가 이미 있으면 압축 파일만 새로 교체합니다.

`gh` CLI로도 실행할 수 있습니다.

```bash
gh workflow run release.yml -f tag=v1.0.0
```

현재 버전은 `cmake -P cmake/base64_version.cmake`로 확인할 수 있습니다.

## 프로젝트 구조

```
.
├── CMakeLists.txt
├── LICENSE                      # BSD 2-Clause License
├── cmake/
│   ├── base64Config.cmake.in    # find_package 설정 파일 템플릿
│   └── base64_version.cmake     # base64.h 에서 버전을 읽는 스크립트
├── include/
│   ├── base64.h                 # 공개 헤더
│   └── base64_export.h          # 심볼 내보내기 매크로 (정적·동적 공용)
├── src/
│   ├── base64.c                 # 한 번에 처리하는 인코딩 / 디코딩
│   ├── base64_stream.c          # 스트리밍 인코딩 / 디코딩
│   └── base64_internal.h        # 내부 공용 정의 (설치하지 않음)
├── test/
│   ├── base64.c                 # 테스트
│   ├── base64_stream.c          # 스트리밍 API 테스트
│   └── consumer/                # find_package / FetchContent 사용 예제 겸 테스트
├── scripts/check-version.sh     # 릴리스 태그와 소스 버전 확인
├── codecov.yml                  # Codecov 설정
└── .github/workflows/
    ├── ci.yml                   # push / PR 마다 실행되는 테스트
    └── release.yml              # 태그 push 시 패키지를 만들어 GitHub Releases 에 업로드
```

## 라이선스

[BSD 2-Clause License](LICENSE)로 배포됩니다. Copyright (c) 2026, RetroTV

상업용을 포함해 자유롭게 사용, 수정, 재배포할 수 있으며, 정적·동적 어느 방식으로 링크하더라도 **사용하는 쪽의 소스 코드를 공개할 의무는 없습니다.** 지켜야 할 조건은 다음 두 가지입니다.

- **소스 코드를 재배포할 때:** [LICENSE](LICENSE)의 저작권 고지, 조건, 면책 조항을 그대로 남겨 주세요.
- **바이너리(이 라이브러리를 넣은 프로그램 포함)를 배포할 때:** 같은 내용을 문서나 "오픈소스 라이선스" 화면 같은 함께 제공하는 자료에 포함해 주세요.

이 소프트웨어는 "있는 그대로" 제공되며, 사용으로 생긴 문제에 대해 저작권자는 책임을 지지 않습니다.
