# Пример модуля заказчика

Заказчику `acme` нужна скидка в товаре, и не больше 20 %. Торговлю ради этого не копируют и не правят: доработка — отдельный модуль поверх модуля `trade`.

- В товаре появляется поле `acme_discount`, оно же — колонка в списке товаров.
- Скидку меньше 0 и больше 20 % не сохранить. Проверяют и клиент, до отправки, и сервер.
- В базе, где `acme` не включён, ничего этого нет.

Исходники платформы и `trade` для сборки не нужны. Каталог самостоятельный: скопируйте его к себе и начинайте с него свой модуль.

## Что где лежит

| Файл | Что в нём |
|---|---|
| `CMakeLists.txt` | Сборка, версия модуля и требования к платформе и `trade` |
| `shared/include/platform/acme/ProductFields.hpp` | Ключ поля: имя и тип |
| `shared/src/AcmeModule.cpp` | Имя и зависимости модуля, поле в товаре, проверка скидки. Работает на клиенте и на сервере |
| `server/src/AcmeServerModule.cpp` | Версия данных модуля. Только сервер |
| `tests/` | Проверка правила и сохранения в базе |

## Собрать

1. Подготовьте платформу: пакет, компилятор и библиотеки — по `README.md` самого пакета. Дальше пакет распакован в `~/platform-dev/platform`. Для тестов на Ubuntu нужен ещё `libgtest-dev`, без него GoogleTest скачается.

2. Поставьте к ней модуль `trade`. Проверьте, что на месте его библиотеки и заголовки:

   ```bash
   ls ~/platform-dev/platform/lib/modules/trade ~/platform-dev/platform/include/modules/trade
   ```

3. Соберите модуль, из его каталога:

   ```bash
   cmake -S . -B build -DCMAKE_PREFIX_PATH=$HOME/platform-dev/platform -DCMAKE_BUILD_TYPE=Release
   cmake --build build
   ```

4. Запустите тесты. Второму нужен PostgreSQL: он создаёт базу `test_…` и удаляет её за собой, без переменной пропускается.

   ```bash
   export PLATFORM_TEST_POSTGRES="host=/var/run/postgresql"
   ctest --test-dir build --output-on-failure
   ```

5. Остановите сервер, если он работает, и поставьте модуль к платформе:

   ```bash
   cmake --install build
   ~/platform-dev/platform/bin/platform_server check-modules
   ```

   Ожидается `acme 1.0.0: годен`.

В Windows — те же шаги в окне `x64 Native Tools Command Prompt for VS`, к первой команде сборки добавьте `-G Ninja`. Сервера там нет, поэтому собирается и проверяется только общая часть, а `check-modules` не запускают.

## Попробовать

База `shop` с торговлей и скидкой. Настройки сервера — `~/platform-dev/server.conf`:

```bash
echo 'modules = trade, acme' > ~/platform-dev/infobases/shop.conf
~/platform-dev/platform/bin/platform_server --config ~/platform-dev/server.conf create-infobase shop
```

В уже готовую базу модуль добавляют так же, только последняя команда — `update-infobase shop`. Дальше запустите сервер и подключитесь клиентом: в карточке товара есть поле «Скидка, % (acme_discount)», а со скидкой 25 он не сохранится.

## Когда пересобирать

Вышла новая версия платформы или `trade` — поставьте её и соберите модуль заново. Нужно ли это, скажет `check-modules`: «собран с другими заголовками модуля trade».
