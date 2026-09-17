#!/usr/bin/env bash

set -euo pipefail

repo_root="${1:-$(pwd)}"
cd "${repo_root}"

fail=0

check_no_matches() {
  local label="$1"
  local path="$2"
  local pattern="$3"

  local matches
  matches="$(grep -RInE \
    --include='*.hpp' \
    --include='*.cpp' \
    --include='*.ipp' \
    "${pattern}" "${path}" || true)"

  if [[ -n "${matches}" ]]; then
    echo "Layering violation in ${label}:"
    echo "${matches}"
    echo
    fail=1
  fi
}

# defs must be independent of ds and endec.
check_no_matches \
  "defs" \
  "itksw/pix/defs" \
  '#include "itksw/pix/(ds|endec)/|itksw::pix::(ds|endec)::'

# ds may depend on defs, but not on endec.
# Python bindings under src/itksw/pix/ds are excluded for now on purpose.
check_no_matches \
  "ds" \
  "itksw/pix/ds" \
  '#include "itksw/pix/endec/|itksw::pix::endec::'

if [[ "${fail}" -ne 0 ]]; then
  exit 1
fi

echo "Layering checks passed."
