#pragma once

#include <platform/kernel/Module.hpp>

#include <vector>

namespace platform::acme {

// Доработка торговли: скидка в товаре, не больше 20 %. Своих Record у модуля нет.
class AcmeModule final : public kernel::Module {
public:
    kernel::ModuleDescriptor descriptor() const override;
    std::vector<kernel::RecordDescriptor> records() const override { return {}; }
    // Поля в Record других модулей.
    void extend(kernel::SchemaBuilder& builder) const override;
    // Проверка перед сохранением: её выполняют и клиент, и сервер.
    std::vector<kernel::ValidationError> check(const kernel::Record& record) const override;
};

} // namespace platform::acme
