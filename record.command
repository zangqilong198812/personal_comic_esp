#!/bin/zsh
cd "$(dirname "$0")" || exit 1
exec "$HOME/.platformio/penv/bin/python" record.py "$@"
