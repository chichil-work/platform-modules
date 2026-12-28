# Модули Platform

Прикладные модули платформы автоматизации бизнес-процессов. Каждый подкаталог со своим `CMakeLists.txt` — модуль, сборка находит его сама.

- `trade` — демо-торговля: единицы, номенклатура, склады, поступления.

В `examples` лежат примеры для прикладных разработчиков, вместе с модулями они не ставятся:

- [`examples/acme`](examples/acme/README.md) — модуль заказчика: добавляет в товар скидку, не больше 20 %. Самостоятельный проект с пошаговой инструкцией. Тест `Examples.Acme` собирает его по ней.

Исходники платформы не нужны: модули собираются с её пакетом. Что в пакете и что установить на компьютер — в `README.md` самого пакета. Для тестов на Ubuntu нужен ещё `libgtest-dev`.

## Пакет платформы

Пакеты лежат в открытом репозитории `platform-releases`: выпущенные версии и предварительный `dev`, который меняется вместе с платформой. Файл — под свою систему:

| Пресет | Файл пакета |
|---|---|
| `release`, `debug` | `platform-ВЕРСИЯ-ubuntu-24.04.tar.gz` или `…-26.04.tar.gz` |
| `asan` | то же с `-asan` |
| `windows-release` | `platform-ВЕРСИЯ-windows-release.zip` |
| `windows-debug` | `platform-ВЕРСИЯ-windows-debug.zip` |

Например, предварительный пакет для Ubuntu 24.04:

```bash
mkdir -p ~/platform-dev/platform
curl -L https://github.com/ВЛАДЕЛЕЦ/platform-releases/releases/download/dev/platform-dev-ubuntu-24.04.tar.gz \
  | tar xz --strip-components=1 -C ~/platform-dev/platform
```

## Сборка и тесты

Путь к пакету нужен один раз, сборка его запомнит:

```bash
cmake --preset release -DCMAKE_PREFIX_PATH=$HOME/platform-dev/platform
cmake --build --preset release
ctest --preset release
```

Тестам, которые обновляют базу, нужен PostgreSQL. Они запускают сервер из пакета и создают базы с именами `test_…`, а потом удаляют их. Без этой переменной такие тесты пропускаются:

```bash
export PLATFORM_TEST_POSTGRES="host=/var/run/postgresql"
```

В Windows — то же с `windows-release`, в окне `x64 Native Tools Command Prompt for VS`. Сборка лежит в `C:\platform-build\modules`. Сервера там нет, собираются и проверяются только общие части модулей.

## Попробовать

Команда ставит модули в тот же пакет, после неё их видят его сервер и клиент. Открытые заголовки она кладёт в `include/modules`: с ними собирают модули, которые дополняют эти.

```bash
cmake --install build/release
~/platform-dev/platform/bin/platform_server check-modules
```

Ожидается `trade 2.0.0: годен`. Как создать базу с модулем — в `README.md` пакета. Работающий сервер перед установкой остановите.

## Правка

- Версия модуля и требования к платформе — в его `CMakeLists.txt`, вызов `platform_add_module`. Версию меняют при каждом выпуске.
- Прежняя версия `trade` для теста обновления — в `trade/tests/version1`. Она заморожена, её не правят.
- Формат проверяет `clang-format` 18:

  ```bash
  find . -path ./build -prune -o \( -name '*.cpp' -o -name '*.hpp' \) -print0 | xargs -0 clang-format -i
  ```

- CI собирает модули с последней выпущенной платформой и с предварительным пакетом: после каждого push и раз в неделю. Пока выпущенной версии нет, первая проверка пропускается.
