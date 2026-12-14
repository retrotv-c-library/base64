# include/base64.h 의 BASE64_VERSION_MAJOR / MINOR / PATCH 를 읽어서
# BASE64_VERSION (예: 1.2.3) 과 BASE64_VERSION_MAJOR / MINOR / PATCH 변수를 만든다.
#
#   CMakeLists.txt:  include(cmake/base64_version.cmake)
#   명령줄 / CI:      cmake -P cmake/base64_version.cmake   -> 버전 문자열 출력

set(_base64_header "${CMAKE_CURRENT_LIST_DIR}/../include/base64.h")

file(STRINGS "${_base64_header}" _base64_version_lines
     REGEX "^#define BASE64_VERSION_(MAJOR|MINOR|PATCH)[ \t]+[0-9]+")

foreach(_base64_part MAJOR MINOR PATCH)
    set(_base64_value "")
    foreach(_base64_line IN LISTS _base64_version_lines)
        if(_base64_line MATCHES "^#define BASE64_VERSION_${_base64_part}[ \t]+([0-9]+)")
            set(_base64_value "${CMAKE_MATCH_1}")
        endif()
    endforeach()
    if(_base64_value STREQUAL "")
        message(FATAL_ERROR "${_base64_header} 에서 BASE64_VERSION_${_base64_part} 를 찾을 수 없습니다.")
    endif()
    set(BASE64_VERSION_${_base64_part} "${_base64_value}")
endforeach()

set(BASE64_VERSION "${BASE64_VERSION_MAJOR}.${BASE64_VERSION_MINOR}.${BASE64_VERSION_PATCH}")

unset(_base64_header)
unset(_base64_version_lines)
unset(_base64_part)
unset(_base64_value)
unset(_base64_line)

# cmake -P 로 직접 실행했을 때는 버전만 표준 출력에 찍는다
if(CMAKE_SCRIPT_MODE_FILE STREQUAL CMAKE_CURRENT_LIST_FILE)
    execute_process(COMMAND ${CMAKE_COMMAND} -E echo "${BASE64_VERSION}")
endif()
