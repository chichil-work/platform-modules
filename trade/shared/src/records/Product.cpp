#include <platform/trade/records/Product.hpp>
#include <platform/trade/records/Unit.hpp>

namespace platform::trade {

kernel::RecordDescriptor Product::describe() {
    using kernel::FieldType;
    return {
        std::string(kRecordName),
        kernel::FieldSet({
            {std::string(kTitle.name), FieldType::string(200), true},
            {std::string(kUnit.name), FieldType::reference(std::string(Unit::kRecordName)), true},
        })};
}

} // namespace platform::trade
