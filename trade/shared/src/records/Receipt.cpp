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
            {.name = date,
             .type = FieldType::date(),
             .required = true,
             .sortable = true,
             .title = "Дата"},
            {.name = comment, .type = FieldType::text(), .title = "Комментарий"},
            // С версии 2. В поступлениях версии 1 пусто, заполняется при следующем изменении.
            {.name = warehouse,
             .type = FieldType::reference(std::string(Warehouse::kRecordName)),
             .required = true,
             .title = "Склад"},
        }),
        .tableParts = {{.name = std::string(Line::kPartName),
                        .fields = kernel::FieldSet({
                            {.name = std::string(Line::kProduct.name),
                             .type = FieldType::reference(std::string(Product::kRecordName)),
                             .required = true,
                             .title = "Товар"},
                            {.name = std::string(Line::kQuantity.name),
                             .type = FieldType::decimal(15, 3),
                             .required = true,
                             .title = "Количество"},
                            // Прежнее имя не удаляется, пока есть базы версии 1 (D-051).
                            {.name = std::string(Line::kPurchasePrice.name),
                             .type = FieldType::decimal(15, 2),
                             .required = true,
                             .previousNames = {"price"},
                             .title = "Закупочная цена"},
                        }),
                        .title = "Товары"}},
        .listFields = {date, warehouse, comment},
        .title = "Поступления",
    };
}

} // namespace platform::trade
