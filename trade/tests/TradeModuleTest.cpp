#include <platform/kernel/DynamicLibrary.hpp>
#include <platform/kernel/Module.hpp>
#include <platform/kernel/PlatformModule.hpp>
#include <platform/kernel/Record.hpp>
#include <platform/trade/records/Product.hpp>
#include <platform/trade/records/Receipt.hpp>
#include <platform/trade/records/Unit.hpp>
#include <platform/trade/records/Warehouse.hpp>

#include <gtest/gtest.h>

using namespace platform::kernel;
using namespace platform::trade;

namespace {

// Файл библиотеки: Windows не ставит перед именем lib.
#ifdef _WIN32
constexpr const char* kLibrary = MODULES_DIR "/trade/platform_trade.dll";
#else
constexpr const char* kLibrary = MODULES_DIR "/trade/libplatform_trade.so";
#endif

Schema makeSchema() {
    // Схема хранит ссылки на модули.
    static const PlatformModule platformModule{};
    const DynamicLibrary library(kLibrary);
    const Module* tradeModule = library.function<const Module*()>("platform_shared_module_trade")();
    return buildSchema({&platformModule, tradeModule});
}

} // namespace

// Ключ с неверным именем или типом дал бы KernelError.
TEST(TradeModule, KeysMatchDescriptions) {
    const Schema schema = makeSchema();

    Record unit = Record::create(schema.get(Unit::kRecordName));
    unit.set(Unit::kTitle, "шт");
    EXPECT_TRUE(unit.validate().empty());

    Record product = Record::create(schema.get(Product::kRecordName));
    product.set(Product::kTitle, "Болт");
    product.set(Product::kUnit, unit.id());
    EXPECT_TRUE(product.validate().empty());

    Record warehouse = Record::create(schema.get(Warehouse::kRecordName));
    warehouse.set(Warehouse::kTitle, "Основной склад");
    EXPECT_TRUE(warehouse.validate().empty());

    Record receipt = Record::create(schema.get(Receipt::kRecordName));
    receipt.set(Receipt::kDate, Date::parse("2026-12-17"));
    receipt.set(Receipt::kComment, "Первая поставка");
    receipt.set(Receipt::kWarehouse, warehouse.id());
    auto& line = receipt.tablePart(Receipt::Line::kPartName).addRow();
    line.set(Receipt::Line::kProduct, product.id());
    line.set(Receipt::Line::kQuantity, Decimal(100));
    line.set(Receipt::Line::kPurchasePrice, Decimal::parse("12.50"));
    EXPECT_TRUE(receipt.validate().empty());
}
