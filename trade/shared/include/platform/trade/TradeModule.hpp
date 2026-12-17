#pragma once

#include <platform/kernel/FieldKey.hpp>
#include <platform/kernel/SchemaBuilder.hpp>

#include <string>
#include <string_view>

// Демо-конфигурация: на ней проверяется каждый этап платформы.
namespace platform::trade {

inline constexpr std::string_view kTradeModuleName = "trade";

// Единица измерения.
struct Unit {
    static constexpr std::string_view kRecordName = "trade_unit";
    static constexpr kernel::FieldKey<std::string> kTitle{"title"};
};

// Номенклатура.
struct Product {
    static constexpr std::string_view kRecordName = "trade_product";
    static constexpr kernel::FieldKey<std::string> kTitle{"title"};
    static constexpr kernel::FieldKey<kernel::Uuid> kUnit{"unit"};
};

// Поступление товаров.
struct Receipt {
    static constexpr std::string_view kRecordName = "trade_receipt";
    static constexpr kernel::FieldKey<kernel::Date> kDate{"date"};
    static constexpr kernel::FieldKey<std::string> kComment{"comment"};

    // Строка табличной части.
    struct Line {
        static constexpr std::string_view kPartName = "lines";
        static constexpr kernel::FieldKey<kernel::Uuid> kProduct{"product"};
        static constexpr kernel::FieldKey<kernel::Decimal> kQuantity{"quantity"};
        static constexpr kernel::FieldKey<kernel::Decimal> kPrice{"price"};
    };
};

// Вызывается после addPlatformModule. Таблицы сервер приводит к этим описаниям сам (D-049).
// Переименовали Record, табличную часть или поле - укажите прежнее имя в previousNames.
void addTradeModule(kernel::SchemaBuilder& builder);

} // namespace platform::trade
