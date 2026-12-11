#!/usr/bin/env bash

##
## Look in full_tests for machines with exclusively machine-implemented translators.
##
set -euo pipefail

usage() {
	echo "Usage: $0" >&2
	exit 2
}

# must be exactly zero arguments
[[ $# -eq 0 ]] || usage
# skip directories having intentionally defective FSMLang files
find test/full_test* \
  \( -path 'test/full_test43' -o \
     -path 'test/full_test12' -o \
     -path 'test/full_test44' -o \
     -path 'test/full_test42' -o \
     -path 'test/full_test40' -o \
     -path 'test/full_test131' -o \
     -path 'test/full_test39'    \
   \) -prune -o \
  -type f -name '*.fsm' -exec $FSM -s -M --find-on-exclusively-machine-implemented-translators '{}' \;

