#!/usr/bin/env bash
# 릴리스 태그가 소스의 버전과 맞는지 확인한다.
#
#   사용법: scripts/check-version.sh v1.2.3 [소스 경로]
#           소스 경로를 생략하면 이 스크립트가 있는 저장소를 검사한다.
#
# 확인 내용
#   1. 태그와 include/base64.h 의 BASE64_VERSION_MAJOR / MINOR / PATCH 가 같은지
#   2. README.md 의 GIT_TAG 예시가 모두 같은 태그를 가리키는지
#
# 태그를 만들기 전에 로컬에서 먼저 돌려 보면 좋다. CI(release.yml)도 같은 스크립트를 쓴다.
set -euo pipefail

if [ $# -lt 1 ] || [ $# -gt 2 ]; then
    echo "사용법: $0 v<버전> [소스 경로]   (예: $0 v1.2.3)" >&2
    exit 2
fi

cd "${2:-$(dirname "$0")/..}"

tag="$1"
if ! [[ "$tag" =~ ^v[0-9]+\.[0-9]+\.[0-9]+$ ]]; then
    echo "::error::태그는 v1.2.3 형식이어야 합니다: $tag"
    exit 1
fi

ver="$(cmake -P cmake/base64_version.cmake)"
echo "태그: $tag / base64.h: $ver"

if [ "${tag#v}" != "$ver" ]; then
    echo "::error file=include/base64.h::태그($tag)와 base64.h 의 버전($ver)이 다릅니다. BASE64_VERSION_MAJOR / MINOR / PATCH 를 확인하세요."
    exit 1
fi

stale="$(grep -nE 'GIT_TAG[[:space:]]+v[0-9]' README.md | grep -vE "GIT_TAG[[:space:]]+${tag}([^0-9.]|$)" || true)"
if [ -n "$stale" ]; then
    echo "::error file=README.md::README 의 GIT_TAG 가 $tag 가 아닙니다:"
    echo "$stale"
    exit 1
fi

echo "버전 확인 완료: $tag"
