#!/usr/bin/env bash
# Find the SeriousProton repo and branch to build against.
# Prints repo=<owner>/SeriousProton and ref=<branch> on stdout, in the format of the Actions runner-provided $GITHUB_OUTPUT file; logs go to stderr.
#
# Inputs: GITHUB_HEAD_REF, GITHUB_BASE_REF, GITHUB_REF (set by Actions),
# GITHUB_HEAD_OWNER (PR head repo owner; passed in by the workflow).

set -e

echo "GITHUB_REF: ${GITHUB_REF}" >&2
echo "GITHUB_HEAD_REF: ${GITHUB_HEAD_REF}" >&2
echo "GITHUB_BASE_REF: ${GITHUB_BASE_REF}" >&2
echo "GITHUB_HEAD_OWNER: ${GITHUB_HEAD_OWNER}" >&2

# Candidates as owner:ref. A PR from a fork pairs with a same-named branch on
# the author's SeriousProton fork, so try that first.
CANDIDATES=()
if [ -n "${GITHUB_HEAD_OWNER}" ] && [ -n "${GITHUB_HEAD_REF}" ]; then
  CANDIDATES+=( "${GITHUB_HEAD_OWNER}:${GITHUB_HEAD_REF}" )
fi
for ref in "${GITHUB_HEAD_REF}" "${GITHUB_BASE_REF}" "${GITHUB_REF}" "master"; do
  CANDIDATES+=( "Daid:${ref}" )
done

for candidate in "${CANDIDATES[@]}"
do
  owner="${candidate%%:*}"
  git_ref_name="${candidate#*:}"
  if [ -z "${git_ref_name}" ]; then
    continue
  fi
  git_ref_name="$(basename "${git_ref_name}")"
  # Skip refs/pull/1234/merge as pull requests use it as GITHUB_REF
  if [[ "${git_ref_name}" == "merge" ]]; then
    echo "Skip [${git_ref_name}]" >&2
    continue
  fi
  # A missing fork makes ls-remote fail; treat that as not found instead of aborting under set -e.
  output="$(GIT_TERMINAL_PROMPT=0 git ls-remote --heads "https://github.com/${owner}/SeriousProton" "${git_ref_name}" || true)"
  if [ -n "${output}" ]; then
    echo "Found SeriousProton branch [${owner}/${git_ref_name}]." >&2
    echo "repo=${owner}/SeriousProton"
    echo "ref=${git_ref_name}"
    exit 0
  fi
  echo "Could not find SeriousProton branch [${owner}/${git_ref_name}], trying next." >&2
done

echo "No SeriousProton branch found." >&2
exit 1
