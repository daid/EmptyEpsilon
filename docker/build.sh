#!/usr/bin/env bash

# Abort at the first error.
set -e

SCRIPT_DIR="$( cd "$( dirname "${BASH_SOURCE[0]}" )" >/dev/null 2>&1 && pwd )"
PROJECT_DIR="$( cd "${SCRIPT_DIR}/.." && pwd )"

SP="$("${PROJECT_DIR}/.github/scripts/resolve-seriousproton.sh")"
SERIOUS_PROTON_REPO="$(sed -n 's/^repo=//p' <<< "${SP}")"
SERIOUS_PROTON_BRANCH="$(sed -n 's/^ref=//p' <<< "${SP}")"

echo "Using SeriousProton ${SERIOUS_PROTON_REPO} branch ${SERIOUS_PROTON_BRANCH} ..."

git clone --depth=1 -b "${SERIOUS_PROTON_BRANCH}" "https://github.com/${SERIOUS_PROTON_REPO}.git" "${PROJECT_DIR}"/SeriousProton

mkdir build
cd build
cmake .. -DSERIOUS_PROTON_DIR=$PROJECT_DIR/SeriousProton/
make

