#pragma once

#include <platform/kernel/FieldKey.hpp>
#include <platform/kernel/RecordDescriptor.hpp>

#include <string>
#include <string_view>

namespace platform::trade {

// Единица измерения.
struct Unit {
    static constexpr std::string_view kRecordName = "trade_unit";
    static constexpr kernel::FieldKey<std::string> kTitle{"title"};

    static kernel::RecordDescriptor describe();
};

} // namespace platform::trade
