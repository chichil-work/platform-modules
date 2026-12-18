#pragma once

#include <platform/kernel/Module.hpp>

#include <string_view>
#include <vector>

// Демо-конфигурация: на ней проверяется каждый этап платформы.
namespace platform::trade {

inline constexpr std::string_view kTradeModuleName = "trade";

// Таблицы сервер приводит к описаниям Record сам (D-049). Новый Record - пара файлов
// records/<Имя>.hpp и records/<Имя>.cpp со struct <Имя> и static describe(), больше ничего:
// records() создаёт CMake по этим файлам (D-056). Переименовали Record, табличную часть или
// поле - укажите прежнее имя в previousNames.
class TradeModule final : public kernel::Module {
public:
    kernel::ModuleDescriptor descriptor() const override;
    std::vector<kernel::RecordDescriptor> records() const override;
};

} // namespace platform::trade
