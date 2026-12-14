# base64 를 다른 프로젝트에서 가져다 쓰는 방식이 실제로 동작하는지 확인하는 예제 프로젝트
#
#   find_package:  cmake -S test/consumer -B build-consumer -DCMAKE_PREFIX_PATH=<설치 경로> [-DBASE64_CONSUMER_COMPONENT=static|shared]
#   FetchContent:  cmake -S test/consumer -B build-consumer -DBASE64_CONSUMER_MODE=fetchcontent
cmake_minimum_required(VERSION 3.21)
project(base64_consumer LANGUAGES C)

set(BASE64_CONSUMER_MODE "find_package" CACHE STRING "find_package 또는 fetchcontent")
set(BASE64_CONSUMER_COMPONENT "" CACHE STRING "find_package 에 넘길 컴포넌트 (static, shared, 비우면 자동)")

if(BASE64_CONSUMER_MODE STREQUAL "fetchcontent")
    include(FetchContent)
    # 실제 사용 시에는 SOURCE_DIR 대신 GIT_REPOSITORY / GIT_TAG 를 쓴다
    FetchContent_Declare(base64 SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/../..)
    FetchContent_MakeAvailable(base64)

    # 하위 프로젝트로 들어갔을 때 base64 의 테스트가 빌드되면 안 된다
    if(TARGET test_app)
        message(FATAL_ERROR "FetchContent 로 가져왔는데 base64 의 test_app 이 생성되었습니다.")
    endif()
elseif(BASE64_CONSUMER_COMPONENT)
    find_package(base64 1.0 REQUIRED COMPONENTS ${BASE64_CONSUMER_COMPONENT})
    message(STATUS "base64 ${base64_VERSION} (${base64_LIBRARY_TYPE}) 사용")
else()
    find_package(base64 1.0 REQUIRED)
    message(STATUS "base64 ${base64_VERSION} (${base64_LIBRARY_TYPE}) 사용")
endif()

add_executable(consumer main.c)
target_link_libraries(consumer PRIVATE base64::base64)

# Windows 에서 동적 라이브러리를 쓰면 실행 파일 옆에 DLL 이 있어야 한다
get_target_property(_base64_type base64::base64 TYPE)
if(WIN32 AND _base64_type STREQUAL "SHARED_LIBRARY")
    add_custom_command(TARGET consumer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                $<TARGET_RUNTIME_DLLS:consumer> $<TARGET_FILE_DIR:consumer>
        COMMAND_EXPAND_LISTS
    )
endif()

enable_testing()
add_test(NAME consumer COMMAND consumer)
