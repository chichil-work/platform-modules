#include <platform/trade/records/Warehouse.hpp>

namespace platform::trade {

kernel::RecordDescriptor Warehouse::describe() {
    using kernel::FieldType;
    return {std::string(kRecordName), kernel::FieldSet({
                                          {std::string(kTitle.name), FieldType::string(100), true},
                                      })};
}

} // namespace platform::trade
