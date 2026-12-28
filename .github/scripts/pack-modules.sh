#!/bin/bash
# pack-modules.sh СБОРКА ПАКЕТ: складывает в build/archives по архиву на каждый модуль. ПАКЕТ -
# распакованный пакет платформы, с которым собрана СБОРКА; имя его каталога, например
# ubuntu-24.04-asan, попадает в имя архива. Запускать в корне репозитория.
set -euo pipefail
build=$1 platform=$2
system=$(basename "$platform")
# Под Windows CMake нужен путь вида D:/a.
root=$(pwd -W 2> /dev/null || pwd)

label=dev
if [ "$GITHUB_REF_TYPE" = tag ]; then
  label=
fi
cmake --install "$build" --prefix "$root/build/installed/$system" > /dev/null
cmake "-DINSTALLED=$root/build/installed/$system" "-DSYSTEM=$system" "-DLABEL=$label" \
  "-DOUTPUT=$root/build/archives" -P "$platform/lib/cmake/Platform/PackModules.cmake"
