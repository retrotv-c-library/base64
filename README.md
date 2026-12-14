# base64

[![CI](https://github.com/retrotv-dynamic-library/base64/actions/workflows/ci.yml/badge.svg)](https://github.com/retrotv-dynamic-library/base64/actions/workflows/ci.yml)
[![codecov](https://codecov.io/gh/retrotv-dynamic-library/base64/branch/main/graph/badge.svg)](https://codecov.io/gh/retrotv-dynamic-library/base64)

C17로 작성된 Base64 인코딩/디코딩 라이브러리입니다. 표준 C만 사용하므로 Linux, macOS, Windows에서 같은 코드로 빌드되며, 정적 라이브러리와 동적 라이브러리 중 하나를 골라 만들 수 있습니다.

- 표준 Base64 (RFC 4648, `+` `/` 문자와 `=` 패딩)
- 결과 버퍼를 호출하는 쪽에서 준비하는 방식이라 라이브러리 안에서 메모리를 할당하지 않음
- 필요한 버퍼 크기를 미리 알아내는 기능 제공

## 요구 사항

- CMake 3.15 이상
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
| Windows (MSVC) | `base64.lib` | `test_app.exe` |

### 동적 라이브러리로 빌드

```bash
cmake -S . -B build -DBUILD_SHARED_LIBS=ON -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

| OS | 결과물 |
|---|---|
| Linux | `libbase64.so` |
| macOS | `libbase64.dylib` |
| Windows (MSVC) | `base64.dll` + `base64.lib` (임포트 라이브러리) |

> 같은 `build/` 폴더에서 정적/동적 빌드를 바꿀 때는 `-DBUILD_SHARED_LIBS=ON` 또는 `OFF`를 다시 지정해야 합니다. CMake는 이전에 준 값을 캐시에 기억하기 때문입니다.

### CMake 옵션

| 옵션 | 기본값 | 설명 |
|---|---|---|
| `BUILD_SHARED_LIBS` | `OFF` | `ON`이면 동적 라이브러리, `OFF`이면 정적 라이브러리로 빌드 |
| `ENABLE_COVERAGE` | `OFF` | `ON`이면 테스트 커버리지 측정 코드를 넣어 빌드 (GCC / Clang 전용) |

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
cmake -S . -B build-cov -DENABLE_COVERAGE=ON -DCMAKE_BUILD_TYPE=Debug
cmake --build build-cov
ctest --test-dir build-cov

# 터미널에 요약 출력
gcovr -r . --filter src/

# 줄별 HTML 리포트
gcovr -r . --filter src/ --html-details build-cov/coverage.html
```

macOS의 Apple Clang으로 빌드했다면 gcovr 명령에 `--gcov-executable "xcrun llvm-cov gcov"`를 추가해야 합니다.

CI에서는 GitHub Actions가 push와 PR마다 Linux / macOS / Windows, x86_64 / ARM64에서 테스트하고, 커버리지 결과를 Codecov에 올립니다. 설정은 [.github/workflows/ci.yml](.github/workflows/ci.yml)과 [codecov.yml](codecov.yml)에 있습니다.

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

### 다른 CMake 프로젝트에서 사용하기

이 저장소를 하위 폴더(예: `external/base64`)에 넣고 다음과 같이 연결합니다. 헤더 경로는 자동으로 설정됩니다.

```cmake
add_subdirectory(external/base64)
target_link_libraries(my_app PRIVATE base64)
```

## 프로젝트 구조

```
.
├── CMakeLists.txt
├── include/base64.h          # 공개 헤더
├── src/base64.c              # 구현
├── test/base64.c             # 테스트
├── codecov.yml               # Codecov 설정
└── .github/workflows/ci.yml  # GitHub Actions CI
```

`base64_export.h`는 CMake가 빌드할 때 빌드 폴더에 자동으로 만드는 파일이라 저장소에는 없습니다. 에디터에서 이 파일을 찾지 못한다는 오류가 나오면 먼저 CMake configure(`cmake -S . -B build`)를 한 번 실행하세요.
