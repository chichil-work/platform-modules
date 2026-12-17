#pragma once

#include <platform/storage/Reorganization.hpp>

namespace platform::trade {

// Версия и обработчики обновления модуля (D-049). Таблицы сервер приводит к описаниям Record сам.
storage::ModuleUpdates tradeUpdates();

} // namespace platform::trade
