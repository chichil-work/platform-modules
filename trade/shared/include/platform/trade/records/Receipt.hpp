#pragma once

#include <platform/kernel/Date.hpp>
#include <platform/kernel/Decimal.hpp>
#include <platform/kernel/FieldKey.hpp>
#include <platform/kernel/RecordDescriptor.hpp>
#include <platform/kernel/Uuid.hpp>

#include <string>
#include <string_view>

namespace platform::trade {

// Поступление товаров.
struct Receipt {
    static constexpr std::string_view kRecordName = "trade_receipt";
    static constexpr kernel::FieldKey<kernel::Date> kDate{"date"};
    static constexpr kernel::FieldKey<std::string> kComment{"comment"};
    static constexpr kernel::FieldKey<kernel::Uuid> kWarehouse{"warehouse"};

    // Строка табличной части.
    struct Line {
        static constexpr std::string_view kPartName = "lines";
        static constexpr kernel::FieldKey<kernel::Uuid> kProduct{"product"};
        static constexpr kernel::FieldKey<kernel::Decimal> kQuantity{"quantity"};
        static constexpr kernel::FieldKey<kernel::Decimal> kPurchasePrice{"purchase_price"};
    };

    static kernel::RecordDescriptor describe();
};

} // namespace platform::trade
