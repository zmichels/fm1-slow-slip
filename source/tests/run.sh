#!/bin/bash
# Run the panel, audio and storage checks with simulated hardware.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${FM1_BASE:?Set FM1_BASE to the pinned fm1-base checkout}"
export PYTHONDONTWRITEBYTECODE=1
if [ "$(uname -s)" = Darwin ]; then
    export DYLD_FALLBACK_LIBRARY_PATH="${RHEO_TOOLS:-$HOME/.cache/rheo-web/7.0.5}/fribidi_lib:/opt/homebrew/lib:/usr/local/lib:/usr/lib"
fi
py="$FM1_BASE/.venv/bin/python"
# The extra data window lets the host check the AMB-1 sector sentinels.
FM1B_XDATA2=1 "$py" "$FM1_BASE/tools/build.py" app --host
host="$PWD/app/build/host/slip_host"
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
for script in tests/*.txt; do
    echo "Testing $(basename "$script")"
    "$host" "$script" "$out"
done
"$py" tests/flash_guard.py "$host"
