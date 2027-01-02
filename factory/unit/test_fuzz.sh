#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Random playing with the compiler's memory checks on (factory/fuzz.py, D-511, R-1156).
exec python3 "$(dirname "$0")/../fuzz.py"
