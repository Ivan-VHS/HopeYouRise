#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
if (($# > 0)); then
    exec python3 "$SCRIPT_DIR/build_portfolio_bundle.py" --output "$1"
fi
exec python3 "$SCRIPT_DIR/build_portfolio_bundle.py"
