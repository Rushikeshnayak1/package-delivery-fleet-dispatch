#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
if [ ! -x ./dispatch ]; then
    make all
fi
exec ./dispatch "$@"
