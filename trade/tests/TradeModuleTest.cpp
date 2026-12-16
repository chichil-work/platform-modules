#include <platform/kernel/PlatformModule.hpp>
#include <platform/kernel/Record.hpp>
#include <platform/trade/TradeModule.hpp>

#include <gtest/gtest.h>

#include <utility>

using namespace platform::kernel;
using namespace platform::trade;

namespace {

Schema makeSchema() {
    SchemaBuilder builder;
    addPlatformModule(builder);
    addTradeModule(builder);
    return std::move(builder).build();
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

    Record receipt = Record::create(schema.get(Receipt::kRecordName));
    receipt.set(Receipt::kDate, Date::parse("2026-12-17"));
    receipt.set(Receipt::kComment, "Первая поставка");
    auto& line = receipt.tablePart(Receipt::Line::kPartName).addRow();
    line.set(Receipt::Line::kProduct, product.id());
    line.set(Receipt::Line::kQuantity, Decimal(100));
    line.set(Receipt::Line::kPrice, Decimal::parse("12.50"));
    EXPECT_TRUE(receipt.validate().empty());
}
