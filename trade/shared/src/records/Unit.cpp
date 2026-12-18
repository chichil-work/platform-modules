#include <platform/trade/records/Unit.hpp>

namespace platform::trade {

kernel::RecordDescriptor Unit::describe() {
    using kernel::FieldType;
    return {std::string(kRecordName), kernel::FieldSet({
                                          {std::string(kTitle.name), FieldType::string(50), true},
                                      })};
}

} // namespace platform::trade
