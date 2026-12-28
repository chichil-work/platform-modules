#!/bin/bash
# check-module-tag.sh trade-v2.0.0: можно ли выпустить эту версию модуля. Запускать в корне
# репозитория.
set -euo pipefail
tag=$1

if ! [[ $tag =~ ^([a-z][a-z0-9]*)-v([0-9]+\.[0-9]+\.[0-9]+)$ ]]; then
  echo "Метка $tag: нужна вида trade-v2.0.0"
  exit 1
fi
module=${BASH_REMATCH[1]} version=${BASH_REMATCH[2]}
if ! [ -f "$module/CMakeLists.txt" ]; then
  echo "Метка $tag, а модуля $module здесь нет"
  exit 1
fi
actual=$(sed -nE 's/^ +VERSION ([0-9.]+)$/\1/p' "$module/CMakeLists.txt")
if [ "$actual" != "$version" ]; then
  echo "Метка $tag, а в $module/CMakeLists.txt версия $actual"
  exit 1
fi
