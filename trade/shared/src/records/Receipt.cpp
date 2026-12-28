#include <platform/trade/records/Product.hpp>
#include <platform/trade/records/Receipt.hpp>
#include <platform/trade/records/Warehouse.hpp>

namespace platform::trade {

kernel::RecordDescriptor Receipt::describe() {
    using kernel::FieldType;
    const std::string date(kDate.name);
    const std::string comment(kComment.name);
    const std::string warehouse(kWarehouse.name);
    return {
        .name = std::string(kRecordName),
        .fields = kernel::FieldSet({
            {.name = date, .type = FieldType::date(), .required = true, .sortable = true},
            {comment, FieldType::text()},
            // С версии 2. В поступлениях версии 1 пусто, заполняется при следующем изменении.
            {warehouse, FieldType::reference(std::string(Warehouse::kRecordName)), true},
        }),
        .tableParts = {{std::string(Line::kPartName),
                        kernel::FieldSet({
                            {std::string(Line::kProduct.name),
                             FieldType::reference(std::string(Product::kRecordName)), true},
                            {std::string(Line::kQuantity.name), FieldType::decimal(15, 3), true},
                            // Прежнее имя не удаляется, пока есть базы версии 1 (D-051).
                            {.name = std::string(Line::kPurchasePrice.name),
                             .type = FieldType::decimal(15, 2),
                             .required = true,
                             .previousNames = {"price"}},
                        })}},
        .listFields = {date, warehouse, comment},
        .title = "Поступления",
    };
}

} // namespace platform::trade
