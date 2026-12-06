#!/bin/sh
set -eu

if [ "$#" -ne 4 ]; then
    printf 'Usage: %s LOADER PORT BAUD FIRMWARE.bin\n' "${0##*/}" >&2
    exit 2
fi

loader=$1
port=$2
baud=$3
firmware=$4

if [ -z "$port" ]; then
    printf '%s\n' 'MAX1000 upload: select the board serial port.' >&2
    exit 1
fi

if [ ! -f "$loader" ] || [ ! -x "$loader" ]; then
    printf 'MAX1000 upload: UART loader is missing or is not executable: %s\n' "$loader" >&2
    printf '%s\n' 'Build the host UART loader as described in docs/uart.md.' >&2
    exit 1
fi

exec "$loader" "$port" "$baud" upload "$firmware"
