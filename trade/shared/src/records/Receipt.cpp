#include <platform/trade/records/Product.hpp>
#include <platform/trade/records/Receipt.hpp>
#include <platform/trade/records/Warehouse.hpp>

namespace platform::trade {

kernel::RecordDescriptor Receipt::describe() {
    using kernel::FieldType;
    return {std::string(kRecordName),
            kernel::FieldSet({
                {std::string(kDate.name), FieldType::date(), true},
                {std::string(kComment.name), FieldType::text()},
                // С версии 2. В поступлениях версии 1 пусто, заполняется при следующем изменении.
                {std::string(kWarehouse.name),
                 FieldType::reference(std::string(Warehouse::kRecordName)), true},
            }),
            {{std::string(Line::kPartName),
              kernel::FieldSet({
                  {std::string(Line::kProduct.name),
                   FieldType::reference(std::string(Product::kRecordName)), true},
                  {std::string(Line::kQuantity.name), FieldType::decimal(15, 3), true},
                  // Прежнее имя не удаляется, пока есть базы версии 1 (D-051).
                  {std::string(Line::kPurchasePrice.name),
                   FieldType::decimal(15, 2),
                   true,
                   {},
                   {"price"}},
              })}}};
}

} // namespace platform::trade
