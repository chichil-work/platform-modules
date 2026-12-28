#include <platform/trade/records/Product.hpp>
#include <platform/trade/records/Unit.hpp>

namespace platform::trade {

kernel::RecordDescriptor Product::describe() {
    using kernel::FieldType;
    const std::string title(kTitle.name);
    const std::string unit(kUnit.name);
    return {
        .name = std::string(kRecordName),
        .fields = kernel::FieldSet({
            {.name = title,
             .type = FieldType::string(200),
             .required = true,
             .sortable = true,
             .title = "Наименование"},
            {.name = unit,
             .type = FieldType::reference(std::string(Unit::kRecordName)),
             .required = true,
             .title = "Единица измерения"},
        }),
        .listFields = {title, unit},
        .presentation = title,
        .title = "Товары",
    };
}

} // namespace platform::trade
