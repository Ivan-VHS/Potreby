#!/usr/bin/env bash
set -euo pipefail

SOURCE_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${POTREBY_BUILD_DIR:-${SOURCE_DIR}/build}"
BUILD_TYPE="${CMAKE_BUILD_TYPE:-Release}"
BUILD_TESTING_VALUE="${BUILD_TESTING:-ON}"

if [[ "${BUILD_DIR}" != /* ]]; then
    BUILD_DIR="${SOURCE_DIR}/${BUILD_DIR}"
fi

cmake -S "${SOURCE_DIR}" -B "${BUILD_DIR}" \
    -DCMAKE_BUILD_TYPE="${BUILD_TYPE}" \
    -DBUILD_TESTING="${BUILD_TESTING_VALUE}"

if [[ -n "${CMAKE_BUILD_PARALLEL_LEVEL:-}" ]]; then
    cmake --build "${BUILD_DIR}" --config "${BUILD_TYPE}" \
        --target potreby --parallel "${CMAKE_BUILD_PARALLEL_LEVEL}"
else
    cmake --build "${BUILD_DIR}" --config "${BUILD_TYPE}" \
        --target potreby --parallel
fi

APP="${BUILD_DIR}/bin/potreby"
if [[ ! -x "${APP}" ]]; then
    printf 'Potreby executable was not produced: %s\n' "${APP}" >&2
    exit 1
fi

exec "${APP}" "$@"
