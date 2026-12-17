#!/bin/sh
set -eu
cd "$(dirname "$0")"
{
  echo '// Generated from README.md by update-help.sh'
  echo '#pragma once'
  echo 'const char readmeHelp[] PROGMEM ='
  sed 's/\r$//; s/\\/\\\\/g; s/"/\\"/g; s/^/"/; s/$/\\r\\n"/' README.md
  printf '\n"%s";\n' '--- End of README ---\r\n'
} > Solar_Tracking/ReadmeHelp.h
