#!/bin/bash
# get-platform.sh release|dev КАТАЛОГ СИСТЕМА...: скачивает пакеты платформы и распаковывает каждый
# в КАТАЛОГ/СИСТЕМА, например ubuntu-24.04-asan. release - последняя выпущенная версия, dev -
# предварительный пакет. GH_REPO и GH_TOKEN задаёт задание CI.
set -euo pipefail
channel=$1 folder=$2
shift 2

tag=dev
if [ "$channel" = release ]; then
  tag=$(gh release list --limit 100 --json tagName,isLatest --jq '.[] | select(.isLatest) | .tagName')
  if [ -z "$tag" ]; then
    echo "::notice::В $GH_REPO ещё нет выпущенной версии платформы, проверять не с чем"
    echo "found=false" >> "$GITHUB_OUTPUT"
    exit 0
  fi
fi

mkdir -p "$folder"
cd "$folder"
patterns=(--pattern SHA256SUMS)
for system in "$@"; do
  patterns+=(--pattern "platform-*-$system.*")
done
gh release download "$tag" "${patterns[@]}"
sha256sum --check --ignore-missing SHA256SUMS
for system in "$@"; do
  cmake -E tar xf platform-*-"$system".*
  mv platform-*-"$system" "$system"
  cat "$system/platform.txt"
done
echo "found=true" >> "$GITHUB_OUTPUT"
