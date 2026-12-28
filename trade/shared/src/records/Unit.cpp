#include <platform/trade/records/Unit.hpp>

namespace platform::trade {

kernel::RecordDescriptor Unit::describe() {
    using kernel::FieldType;
    const std::string title(kTitle.name);
    return {
        .name = std::string(kRecordName),
        .fields = kernel::FieldSet({
            {.name = title,
             .type = FieldType::string(50),
             .required = true,
             .sortable = true,
             .title = "Наименование"},
        }),
        .listFields = {title},
        .presentation = title,
        .title = "Единицы измерения",
    };
}

} // namespace platform::trade
