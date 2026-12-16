#include <platform/kernel/PlatformModule.hpp>
#include <platform/trade/TradeModule.hpp>

namespace platform::trade {

namespace {

using kernel::FieldSet;
using kernel::FieldType;

FieldType referenceTo(std::string_view record) {
    return FieldType::reference(std::string(record));
}

} // namespace

void addTradeModule(kernel::SchemaBuilder& builder) {
    builder.addModule({std::string(kTradeModuleName), {std::string(kernel::kPlatformModuleName)}});
    builder.addRecord(kTradeModuleName,
                      {std::string(Unit::kRecordName), FieldSet({
                                                           {"title", FieldType::string(50), true},
                                                       })});
    builder.addRecord(kTradeModuleName, {std::string(Product::kRecordName),
                                         FieldSet({
                                             {"title", FieldType::string(200), true},
                                             {"unit", referenceTo(Unit::kRecordName), true},
                                         })});
    builder.addRecord(kTradeModuleName, {std::string(Receipt::kRecordName),
                                         FieldSet({
                                             {"date", FieldType::date(), true},
                                             {"comment", FieldType::text()},
                                         }),
                                         {{std::string(Receipt::Line::kPartName),
                                           FieldSet({
                                               {"product", referenceTo(Product::kRecordName), true},
                                               {"quantity", FieldType::decimal(15, 3), true},
                                               {"price", FieldType::decimal(15, 2), true},
                                           })}}});
}

} // namespace platform::trade
