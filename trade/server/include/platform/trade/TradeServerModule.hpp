#pragma once

#include <platform/storage/ServerModule.hpp>

#include <vector>

namespace platform::trade {

// Серверная часть модуля trade. Обновления - в TradeUpdates.cpp, демо-данные - в
// TradeDemoData.cpp.
class TradeServerModule final : public storage::ServerModule {
public:
    const kernel::Module& shared() const override;
    // Таблицы сервер приводит к описаниям Record сам, здесь только версия модуля и обработчики
    // того, что не сводится к одному полю.
    storage::ModuleUpdates updates() const override;
    // Единицы, товары и поступления. Часть записей изменена несколько раз разными
    // пользователями, чтобы была видна история. id записей одинаковы во всех базах, первый
    // пакет создаёт единицу "шт".
    std::vector<storage::AuthoredCommit> demoData(const kernel::Schema& schema) const override;
};

} // namespace platform::trade
