#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")"
make all
printf '\nBuild successful. Start the application with: ./dispatch\n'
