#include <platform/acme/AcmeModule.hpp>
#include <platform/acme/ProductFields.hpp>
#include <platform/kernel/ModuleEntry.hpp>
#include <platform/kernel/Record.hpp>
#include <platform/trade/records/Product.hpp>

#include <optional>
#include <string>

namespace platform::acme {

using trade::Product;

// Имя модуля и модули, от которых он зависит.
kernel::ModuleDescriptor AcmeModule::descriptor() const {
    return {"acme", {"platform", "trade"}};
}

void AcmeModule::extend(kernel::SchemaBuilder& builder) const {
    const std::string discount(kDiscount.name);
    builder.extendRecord(
        "acme", Product::kRecordName,
        {{.name = discount, .type = kernel::FieldType::decimal(5, 2), .title = "Скидка, %"}});
    builder.extendList("acme", Product::kRecordName, {discount});
}

// Сюда приходят записи всех Record базы, поэтому сначала - товар ли это.
std::vector<kernel::ValidationError> AcmeModule::check(const kernel::Record& record) const {
    if (record.descriptor().name != Product::kRecordName) {
        return {};
    }
    const std::optional<kernel::Decimal> discount = record.get(kDiscount);
    if (discount && (*discount < kernel::Decimal(0) || *discount > kernel::Decimal(20))) {
        return {{std::string(kDiscount.name), "Скидка должна быть от 0 до 20 %"}};
    }
    return {};
}

} // namespace platform::acme

PLATFORM_SHARED_MODULE(acme, platform::acme::AcmeModule)
