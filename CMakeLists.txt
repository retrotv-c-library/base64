cmake_minimum_required(VERSION 3.15)
project(base64 VERSION 1.0.0 LANGUAGES C)

# C17 표준 사용
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

# 정적(OFF) / 동적(ON) 라이브러리 선택 옵션
option(BUILD_SHARED_LIBS "Build shared libraries" OFF)

# 동적 라이브러리 및 크로스 아키텍처 호환을 위한 PIC 활성화
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

# 라이브러리 타겟 생성
add_library(base64 src/base64.c)

# 심볼 내보내기 헤더(base64_export.h) 자동 생성
include(GenerateExportHeader)
generate_export_header(base64)

# 정적 라이브러리일 때는 dllexport/dllimport 를 붙이지 않도록 함 (Windows MSVC 링크 오류 방지)
if(NOT BUILD_SHARED_LIBS)
    target_compile_definitions(base64 PUBLIC BASE64_STATIC_DEFINE)
endif()

# 헤더 경로 설정 (빌드 시 & 설치 시 분리)
target_include_directories(base64 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}>
    $<INSTALL_INTERFACE:include>
)

# 컴파일러 경고 활성화
if(MSVC)
    target_compile_options(base64 PRIVATE /W4)
else()
    target_compile_options(base64 PRIVATE -Wall -Wextra -Wpedantic)
endif()

# 테스트용 실행 파일 구성
add_executable(test_app test/base64.c)
target_link_libraries(test_app PRIVATE base64)

# 테스트 등록 (ctest 로 실행)
enable_testing()
add_test(NAME base64_test COMMAND test_app)

# 테스트 커버리지 옵션 (GCC / Clang 전용)
option(ENABLE_COVERAGE "Build with --coverage for test coverage" OFF)
if(ENABLE_COVERAGE)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(base64 PRIVATE --coverage -O0 -g)
        target_link_options(base64 PUBLIC --coverage)
        target_compile_options(test_app PRIVATE --coverage -O0 -g)
    else()
        message(WARNING "ENABLE_COVERAGE 는 GCC / Clang 에서만 지원됩니다.")
    endif()
endif()
