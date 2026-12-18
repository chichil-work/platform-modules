#include <platform/trade/records/Product.hpp>
#include <platform/trade/records/Receipt.hpp>

namespace platform::trade {

kernel::RecordDescriptor Receipt::describe() {
    using kernel::FieldType;
    return {std::string(kRecordName),
            kernel::FieldSet({
                {std::string(kDate.name), FieldType::date(), true},
                {std::string(kComment.name), FieldType::text()},
            }),
            {{std::string(Line::kPartName),
              kernel::FieldSet({
                  {std::string(Line::kProduct.name),
                   FieldType::reference(std::string(Product::kRecordName)), true},
                  {std::string(Line::kQuantity.name), FieldType::decimal(15, 3), true},
                  {std::string(Line::kPrice.name), FieldType::decimal(15, 2), true},
              })}}};
}

} // namespace platform::trade
