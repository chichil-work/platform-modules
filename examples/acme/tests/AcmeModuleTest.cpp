#include "AcmeModules.hpp"
#include <platform/acme/ProductFields.hpp>
#include <platform/kernel/Record.hpp>
#include <platform/trade/records/Product.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <string>
#include <vector>

using namespace platform::kernel;
using platform::acme::kDiscount;
using platform::trade::Product;

TEST(AcmeModule, LimitsProductDiscount) {
    const Schema schema = acmeSchema();
    const auto descriptor = schema.get(Product::kRecordName);
    const std::vector<std::string>& list = descriptor->listFields;
    EXPECT_NE(std::find(list.begin(), list.end(), kDiscount.name), list.end());

    Record product = Record::create(descriptor);
    product.set(Product::kTitle, "Болт");
    product.set(Product::kUnit, Uuid::generateV7());
    EXPECT_TRUE(schema.check(product).empty()) << "скидка не указана";

    for (const char* discount : {"0", "20", "20.00"}) {
        product.set(kDiscount, Decimal::parse(discount));
        EXPECT_TRUE(schema.check(product).empty()) << discount;
    }
    for (const char* discount : {"-0.01", "20.01", "25"}) {
        product.set(kDiscount, Decimal::parse(discount));
        const std::vector<ValidationError> errors = schema.check(product);
        ASSERT_EQ(errors.size(), 1U) << discount;
        EXPECT_EQ(errors.front().path, kDiscount.name);
    }
}
