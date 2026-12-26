#include "InfobaseManager.hpp"
#include "InfobaseTest.hpp"
#include "InstalledModules.hpp"
#include "PlatformUpdates.hpp"
#include <platform/kernel/Module.hpp>
#include <platform/kernel/PlatformModule.hpp>
#include <platform/kernel/Record.hpp>
#include <platform/storage/RecordStorage.hpp>
#include <platform/trade/TradeModule.hpp>
#include <platform/trade/records/Product.hpp>
#include <platform/trade/records/Receipt.hpp>
#include <platform/trade/records/Unit.hpp>
#include <platform/trade/records/Warehouse.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

using namespace platform;
using kernel::Decimal;
using kernel::FieldKey;
using kernel::FieldType;
using kernel::Record;
using kernel::Uuid;
using server::Configuration;
using server::configurationOf;
using server::DataLossPolicy;
using server::InfobaseState;
using server::loadInstalledModules;
using server::test::InfobaseTest;
using trade::Product;
using trade::Receipt;
using trade::Unit;
using trade::Warehouse;

namespace {

constexpr FieldKey<Decimal> kPrice{"price"};

// Модуль trade версии 1, как он был выпущен: описание заморожено здесь, чтобы тест проверял
// переход с настоящей прежней версии, а не с той, что получится из текущих файлов.
class TradeVersion1 final : public kernel::Module {
public:
    kernel::ModuleDescriptor descriptor() const override {
        return {std::string(trade::kTradeModuleName), {std::string(kernel::kPlatformModuleName)}};
    }

    std::vector<kernel::RecordDescriptor> records() const override {
        const auto name = [](std::string_view text) { return std::string(text); };
        return {
            {name(Unit::kRecordName),
             kernel::FieldSet({{name(Unit::kTitle.name), FieldType::string(50), true}})},
            {name(Product::kRecordName),
             kernel::FieldSet({
                 {name(Product::kTitle.name), FieldType::string(200), true},
                 {name(Product::kUnit.name), FieldType::reference(name(Unit::kRecordName)), true},
             })},
            {name(Receipt::kRecordName),
             kernel::FieldSet({
                 {name(Receipt::kDate.name), FieldType::date(), true},
                 {name(Receipt::kComment.name), FieldType::text()},
             }),
             {{name(Receipt::Line::kPartName),
               kernel::FieldSet({
                   {name(Receipt::Line::kProduct.name),
                    FieldType::reference(name(Product::kRecordName)), true},
                   {name(Receipt::Line::kQuantity.name), FieldType::decimal(15, 3), true},
                   {name(kPrice.name), FieldType::decimal(15, 2), true},
               })}}},
        };
    }
};

Configuration version1() {
    const kernel::PlatformModule platformModule{};
    const TradeVersion1 tradeModule{};
    return {kernel::buildSchema({&platformModule, &tradeModule}),
            {server::platformUpdates(), {std::string(trade::kTradeModuleName), 1, {}}}};
}

void setFirstPrice(Record& receipt, FieldKey<Decimal> price, Decimal value) {
    kernel::TablePart& lines = receipt.tablePart(Receipt::Line::kPartName);
    kernel::Row* line = lines.findRow(lines.rows().at(0).id());
    ASSERT_NE(line, nullptr);
    line->set(price, value);
}

// Записи базы в одной транзакции. Без commit() изменения откатываются.
class Records {
public:
    Records(const storage::DatabaseServer& databases, const std::string& infobase,
            const kernel::Schema& schema)
        : connection_(databases.connect("infobase_" + infobase)),
          transaction_(connection_->begin()),
          storage_(*transaction_, connection_->dialect(), schema) {}

    Record load(std::string_view record, const Uuid& id) {
        return storage_.load(record, id).value();
    }

    void save(std::vector<const Record*> records) {
        kernel::Commit commit{Uuid::generateV7()};
        for (const Record* record : records) {
            commit.changes.push_back(record->collectChanges());
        }
        storage_.save(commit, kernel::kAdministratorUserId);
    }

    // Цена первой строки поступления в каждой версии записи, через запятую.
    std::string pricesByVersion(const Uuid& receipt, FieldKey<Decimal> price) {
        std::string prices;
        const std::int64_t current = load(Receipt::kRecordName, receipt).version();
        for (std::int64_t version = 1; version <= current; ++version) {
            const std::optional<Record> record =
                storage_.loadVersion(Receipt::kRecordName, receipt, version);
            const std::optional<Decimal> value =
                record ? record->tablePart(Receipt::Line::kPartName).rows().at(0).get(price)
                       : std::nullopt;
            prices += (version == 1 ? "" : ", ") + (value ? value->toString() : "?");
        }
        return prices;
    }

    void commit() { transaction_->commit(); }

private:
    std::unique_ptr<storage::Connection> connection_;
    std::unique_ptr<storage::Transaction> transaction_;
    storage::RecordStorage storage_;
};

} // namespace

// Сквозной сценарий этапа 2: база версии 1 с историей открывается версией 2, снова версией 1 и
// снова версией 2. Данные и история на месте, цена видна под именем той версии, что открыла базу.
TEST_F(InfobaseTest, TradeUpgradeAndRollbackKeepDataAndHistory) {
    const Configuration first = version1();
    const Configuration second = configurationOf(loadInstalledModules(PLATFORM_MODULES).modules);
    const auto open = [this](const Configuration& configuration) {
        EXPECT_EQ(manager(configuration).update(name_, DataLossPolicy::Ask).state,
                  InfobaseState::Ready);
    };
    manager(first).create(name_);

    // Версия 1: поступление и исправление цены.
    Uuid receiptId;
    {
        Records records(*server(), name_, first.schema);
        Record unit = Record::create(first.schema.get(Unit::kRecordName));
        unit.set(Unit::kTitle, "шт");
        Record product = Record::create(first.schema.get(Product::kRecordName));
        product.set(Product::kTitle, "Болт М8х40");
        product.set(Product::kUnit, unit.id());
        Record receipt = Record::create(first.schema.get(Receipt::kRecordName));
        receipt.set(Receipt::kDate, kernel::Date::parse("2026-12-01"));
        kernel::Row& line = receipt.tablePart(Receipt::Line::kPartName).addRow();
        line.set(Receipt::Line::kProduct, product.id());
        line.set(Receipt::Line::kQuantity, Decimal(100));
        line.set(kPrice, Decimal(1250, 2));
        records.save({&unit, &product, &receipt});
        receiptId = receipt.id();

        Record saved = records.load(Receipt::kRecordName, receiptId);
        setFirstPrice(saved, kPrice, Decimal(1190, 2));
        records.save({&saved});
        records.commit();
    }

    // Версия 2: цена под новым именем с историей, склад в старом поступлении пуст.
    open(second);
    {
        Records records(*server(), name_, second.schema);
        EXPECT_EQ(records.pricesByVersion(receiptId, Receipt::Line::kPurchasePrice),
                  "12.50, 11.90");
        Record receipt = records.load(Receipt::kRecordName, receiptId);
        receipt.set(Receipt::kComment, "Склад указан при изменении");
        EXPECT_THROW(records.save({&receipt}), storage::ValidationFailed);
    }
    {
        Records records(*server(), name_, second.schema);
        Record warehouse = Record::create(second.schema.get(Warehouse::kRecordName));
        warehouse.set(Warehouse::kTitle, "Основной склад");
        Record receipt = records.load(Receipt::kRecordName, receiptId);
        receipt.set(Receipt::kWarehouse, warehouse.id());
        records.save({&warehouse, &receipt});
        records.commit();
    }

    // Снова версия 1: цена под прежним именем, склад в удалённом. Версия 1 тоже меняет цену.
    open(first);
    {
        Records records(*server(), name_, first.schema);
        EXPECT_EQ(records.pricesByVersion(receiptId, kPrice), "12.50, 11.90, 11.90");
        Record receipt = records.load(Receipt::kRecordName, receiptId);
        setFirstPrice(receipt, kPrice, Decimal(1150, 2));
        records.save({&receipt});
        records.commit();
    }
    EXPECT_EQ(query(name_, "SELECT count(*) FROM trade_receipt WHERE warehouse__deleted IS NOT "
                           "NULL"),
              "1");

    // И снова версия 2: склад вернулся, вся история цены под новым именем.
    open(second);
    {
        Records records(*server(), name_, second.schema);
        EXPECT_EQ(records.pricesByVersion(receiptId, Receipt::Line::kPurchasePrice),
                  "12.50, 11.90, 11.90, 11.50");
    }
    EXPECT_EQ(query(name_, "SELECT w.title FROM trade_receipt r "
                           "JOIN trade_warehouse w ON w.id = r.warehouse"),
              "Основной склад");
    EXPECT_EQ(query(name_, "SELECT string_agg(DISTINCT column_name, ', ') "
                           "FROM platform_change_value WHERE table_name = 'trade_receipt__lines'"),
              "purchase_price");
    EXPECT_EQ(query(name_, "SELECT count(*) FROM platform__deleted"), "0");
}

// Демо-данные модуля сохраняются обычным сохранением: с версиями, журналом и историей.
TEST_F(InfobaseTest, TradeDemoDataIsSaved) {
    auto infobases = manager(configurationOf(loadInstalledModules(PLATFORM_MODULES).modules));
    infobases.create(name_);
    EXPECT_EQ(infobases.addDemoData(name_).commits, 9U);
    EXPECT_EQ(query(name_, "SELECT count(*) FROM trade_product"), "5");
    EXPECT_EQ(query(name_, "SELECT count(*) FROM trade_receipt__lines"), "6");
    EXPECT_EQ(query(name_, "SELECT string_agg(version || ' ' || deleted, ', ' ORDER BY id) "
                           "FROM trade_receipt"),
              "3 false, 1 false, 2 true");
    // Цена удалённой строки и новая цена болта.
    EXPECT_EQ(query(name_, "SELECT count(*) FROM platform_change_value "
                           "WHERE table_name = 'trade_receipt__lines' "
                           "AND column_name = 'purchase_price'"),
              "2");
}
