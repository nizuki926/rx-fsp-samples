#!/bin/sh

if [ "$#" -eq 0 ]; then
  CONFIGURATION_FILE="../.cproject"
elif [ "$1" = "cmake" ]; then
  CONFIGURATION_FILE="../../cmake/GeneratedCfg.cmake"
fi

if grep -Fq -- '_RX_PZ_SECURE' "$CONFIGURATION_FILE"; then
  touch "secure.o"
fi
