#pragma once

#include <platform/storage/Migration.hpp>

namespace platform::trade {

// Шаги для таблиц модуля. Выпущенный шаг не меняется, новый добавляется в конец.
// Заготовку нового шага печатает команда platform_server draft-migration.
storage::ModuleMigrations tradeMigrations();

} // namespace platform::trade
