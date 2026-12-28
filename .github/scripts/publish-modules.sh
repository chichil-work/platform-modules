#!/bin/bash
# publish-modules.sh АРХИВЫ ПАКЕТ: добавляет к архивам модулей поставки для обеих Ubuntu и выкладывает
# их в релизы. Метка trade-v2.0.0 - новый релиз одного модуля, ветка main - предварительный релиз
# dev, один и тот же при каждом push. ПАКЕТ - распакованный пакет платформы. GH_REPO и GH_TOKEN
# задаёт задание CI, GITHUB_* - GitHub Actions.
set -euo pipefail
script=$(realpath -m "$2")/lib/cmake/Platform/BuildDelivery.cmake

# trade-v2.0.0 -> trade-2.0.0
names='*-dev'
if [ "$GITHUB_REF_TYPE" = tag ]; then
  names=${GITHUB_REF_NAME/-v/-}
fi
mkdir -p "$1"
cd "$1"
shopt -s nullglob
files=($names-*)
if [ ${#files[@]} = 0 ]; then
  echo "::error::Архивов $names нет. Модуль выпускают с выпущенной платформой, а в platform-releases её может ещё не быть"
  exit 1
fi
for linux in $names-ubuntu-24.04.tar.gz; do
  name=${linux%-ubuntu-24.04.tar.gz}
  for ubuntu in 24.04 26.04; do
    cmake "-DSERVER=$name-ubuntu-$ubuntu.tar.gz" "-DLINUX_CLIENT=$linux" \
      "-DWINDOWS_CLIENT=$name-windows-release.zip" -DOUTPUT=. -P "$script"
  done
done
files=($names-*)
sha256sum "${files[@]}" > SHA256SUMS

if [ "$GITHUB_REF_TYPE" = tag ]; then
  # Релиз с этой версией уже есть - ошибка: выпущенное не меняется.
  gh release create "$GITHUB_REF_NAME" "${files[@]}" SHA256SUMS --title "Модуль ${names%-*} ${names##*-}" \
    --notes "В поставку - архив с -delivery для Ubuntu своего сервера. Остальные - для сборки модулей, которые зависят от этого. Собран с платформой $(sed -n 's/^version = //p' "$(dirname "$script")/../../../platform.txt")."
else
  gh release view dev > /dev/null 2>&1 ||
    gh release create dev --prerelease --title "Предварительные модули" --notes "Ещё не готовы"
  gh release upload dev "${files[@]}" SHA256SUMS --clobber
  gh release edit dev --notes "Последняя сборка ветки main с предварительным пакетом платформы: коммит ${GITHUB_SHA:0:12}, $(date -u '+%Y-%m-%d %H:%M') UTC. Меняется без предупреждения."
fi
