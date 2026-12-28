#include <platform/trade/records/Warehouse.hpp>

namespace platform::trade {

kernel::RecordDescriptor Warehouse::describe() {
    using kernel::FieldType;
    const std::string title(kTitle.name);
    return {
        .name = std::string(kRecordName),
        .fields = kernel::FieldSet({
            {.name = title,
             .type = FieldType::string(100),
             .required = true,
             .sortable = true,
             .title = "Наименование"},
        }),
        .listFields = {title},
        .presentation = title,
        .title = "Склады",
    };
}

} // namespace platform::trade
