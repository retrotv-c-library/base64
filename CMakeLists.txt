cmake_minimum_required(VERSION 3.24)

# 버전은 include/base64.h 의 BASE64_VERSION_MAJOR / MINOR / PATCH 에서 읽는다
include(${CMAKE_CURRENT_LIST_DIR}/cmake/base64_version.cmake)
project(
    base64
    VERSION ${BASE64_VERSION}
    DESCRIPTION "Base64 인코딩/디코딩 라이브러리"
    LANGUAGES C
)

# 헤더의 버전을 고치면 다음 빌드 때 CMake 가 자동으로 다시 configure 한다
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS include/base64.h)

include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

# ---------------------------------------------------------------------------
# 옵션
#   다른 프로젝트에 FetchContent / add_subdirectory 로 들어갔을 때 그쪽 설정과
#   충돌하지 않도록 모든 옵션에 BASE64_ 접두사를 붙인다.
#   PROJECT_IS_TOP_LEVEL 은 이 프로젝트를 직접 빌드할 때만 TRUE 이다.
# ---------------------------------------------------------------------------

# 정적(OFF) / 동적(ON). 지정하지 않으면 BUILD_SHARED_LIBS 값을 따른다.
option(BASE64_BUILD_SHARED "Build base64 as a shared library" ${BUILD_SHARED_LIBS})
option(BASE64_BUILD_TESTS "Build base64 tests" ${PROJECT_IS_TOP_LEVEL})
option(BASE64_INSTALL "Generate install rules for base64" ${PROJECT_IS_TOP_LEVEL})
option(BASE64_ENABLE_COVERAGE "Build with --coverage for test coverage (GCC / Clang)" OFF)

if(BASE64_BUILD_SHARED)
    set(BASE64_LIBRARY_TYPE SHARED)
else()
    set(BASE64_LIBRARY_TYPE STATIC)
endif()

# ---------------------------------------------------------------------------
# 라이브러리
# ---------------------------------------------------------------------------
add_library(base64 ${BASE64_LIBRARY_TYPE}
    src/base64.c
    src/base64_stream.c
)
add_library(base64::base64 ALIAS base64)

set_target_properties(base64 PROPERTIES
    C_STANDARD 17
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS OFF
    POSITION_INDEPENDENT_CODE ON
    C_VISIBILITY_PRESET hidden            # BASE64_EXPORT 가 붙은 함수만 동적 라이브러리 밖으로 공개
    VERSION ${PROJECT_VERSION}            # libbase64.so.1.0.0
    SOVERSION ${PROJECT_VERSION_MAJOR}    # libbase64.so.1
    EXPORT_NAME base64
)

# Windows MSVC 에서는 정적 라이브러리(base64.lib)와 DLL 의 임포트 라이브러리(base64.lib)
# 이름이 같아서, 같은 폴더에 둘 다 설치하면 하나가 덮어써진다. 정적 쪽 이름을 바꾼다.
if(MSVC AND NOT BASE64_BUILD_SHARED)
    set_target_properties(base64 PROPERTIES OUTPUT_NAME base64_static)
endif()

# 심볼 내보내기 매크로는 include/base64_export.h 에 있다.
# 동적 라이브러리를 빌드할 때 CMake 가 base64_EXPORTS 를 정의해서 dllexport 가 붙는다.
# 정적 라이브러리일 때는 BASE64_STATIC_DEFINE 을 정의해서 dllexport/dllimport 를 붙이지 않는다.
# PUBLIC 이라 이 라이브러리를 쓰는 쪽에도 자동으로 정의된다.
if(NOT BASE64_BUILD_SHARED)
    target_compile_definitions(base64 PUBLIC BASE64_STATIC_DEFINE)
endif()

# 헤더 경로 설정 (빌드 시 & 설치 시 분리)
target_include_directories(base64 PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

# 컴파일러 경고 활성화 (이 라이브러리를 빌드할 때만 적용)
if(MSVC)
    target_compile_options(base64 PRIVATE /W4)
else()
    target_compile_options(base64 PRIVATE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# 테스트 커버리지 (GCC / Clang 전용)
# ---------------------------------------------------------------------------
if(BASE64_ENABLE_COVERAGE)
    if(CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(base64 PRIVATE --coverage -O0 -g)
        target_link_options(base64 PUBLIC --coverage)
    else()
        message(WARNING "BASE64_ENABLE_COVERAGE 는 GCC / Clang 에서만 지원됩니다.")
    endif()
endif()

# ---------------------------------------------------------------------------
# 테스트 (직접 빌드할 때만 기본으로 켜짐)
# ---------------------------------------------------------------------------
if(BASE64_BUILD_TESTS)
    enable_testing()

    add_executable(test_app test/base64.c)
    target_link_libraries(test_app PRIVATE base64::base64)
    set_target_properties(test_app PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON)
    target_compile_definitions(test_app PRIVATE BASE64_PROJECT_VERSION="${PROJECT_VERSION}")
    add_test(NAME base64_test COMMAND test_app)

    # 스트리밍 API 테스트
    add_executable(test_stream test/base64_stream.c)
    target_link_libraries(test_stream PRIVATE base64::base64)
    set_target_properties(test_stream PROPERTIES C_STANDARD 17 C_STANDARD_REQUIRED ON)
    add_test(NAME base64_stream_test COMMAND test_stream)

    if(BASE64_ENABLE_COVERAGE AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        target_compile_options(test_app PRIVATE --coverage -O0 -g)
        target_compile_options(test_stream PRIVATE --coverage -O0 -g)
    endif()
endif()

# ---------------------------------------------------------------------------
# 설치 및 find_package 지원 (직접 빌드할 때만 기본으로 켜짐)
#   정적 빌드와 동적 빌드를 같은 경로에 각각 설치하면 둘 다 제공할 수 있다.
#   find_package(base64 COMPONENTS static) / COMPONENTS shared 로 골라 쓴다.
# ---------------------------------------------------------------------------
if(BASE64_INSTALL)
    set(BASE64_CONFIG_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/base64)
    string(TOLOWER ${BASE64_LIBRARY_TYPE} BASE64_COMPONENT)

    install(TARGETS base64
        EXPORT base64-targets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    install(FILES
        include/base64.h
        include/base64_export.h
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
    )

    # 정적 / 동적 타겟 정보를 서로 다른 파일로 내보낸다
    install(EXPORT base64-targets
        FILE base64-${BASE64_COMPONENT}-targets.cmake
        NAMESPACE base64::
        DESTINATION ${BASE64_CONFIG_DIR}
    )

    configure_package_config_file(
        cmake/base64Config.cmake.in
        ${CMAKE_CURRENT_BINARY_DIR}/base64Config.cmake
        INSTALL_DESTINATION ${BASE64_CONFIG_DIR}
    )

    write_basic_package_version_file(
        ${CMAKE_CURRENT_BINARY_DIR}/base64ConfigVersion.cmake
        VERSION ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    install(FILES
        ${CMAKE_CURRENT_BINARY_DIR}/base64Config.cmake
        ${CMAKE_CURRENT_BINARY_DIR}/base64ConfigVersion.cmake
        DESTINATION ${BASE64_CONFIG_DIR}
    )
endif()
