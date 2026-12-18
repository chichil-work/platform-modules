#pragma once

#include <platform/kernel/FieldKey.hpp>
#include <platform/kernel/RecordDescriptor.hpp>
#include <platform/kernel/Uuid.hpp>

#include <string>
#include <string_view>

namespace platform::trade {

// Номенклатура.
struct Product {
    static constexpr std::string_view kRecordName = "trade_product";
    static constexpr kernel::FieldKey<std::string> kTitle{"title"};
    static constexpr kernel::FieldKey<kernel::Uuid> kUnit{"unit"};

    static kernel::RecordDescriptor describe();
};

} // namespace platform::trade
