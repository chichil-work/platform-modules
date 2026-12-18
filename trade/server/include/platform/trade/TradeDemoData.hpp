#pragma once

#include <platform/kernel/Schema.hpp>
#include <platform/storage/RecordStorage.hpp>

#include <vector>

namespace platform::trade {

// Демо-данные: единицы, товары и поступления. Часть записей изменена несколько раз разными
// пользователями, чтобы была видна история. Сервер сохраняет пакеты по порядку обычным
// сохранением (команда add-demo-data). id записей одинаковы во всех базах, первый пакет
// создаёт единицу "шт". schema - с модулем trade.
std::vector<storage::AuthoredCommit> tradeDemoData(const kernel::Schema& schema);

} // namespace platform::trade
