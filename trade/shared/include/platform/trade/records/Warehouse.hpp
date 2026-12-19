#pragma once

#include <platform/kernel/FieldKey.hpp>
#include <platform/kernel/RecordDescriptor.hpp>

#include <string>
#include <string_view>

namespace platform::trade {

// Склад. С версии 2 модуля.
struct Warehouse {
    static constexpr std::string_view kRecordName = "trade_warehouse";
    static constexpr kernel::FieldKey<std::string> kTitle{"title"};

    static kernel::RecordDescriptor describe();
};

} // namespace platform::trade
