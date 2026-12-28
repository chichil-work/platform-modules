#include "version1/TradeVersion1.hpp"
#include <platform/kernel/DynamicLibrary.hpp>
#include <platform/kernel/Module.hpp>
#include <platform/kernel/PlatformModule.hpp>
#include <platform/kernel/Record.hpp>
#include <platform/storage/DatabaseServer.hpp>
#include <platform/storage/RecordStorage.hpp>
#include <platform/trade/records/Product.hpp>
#include <platform/trade/records/Receipt.hpp>
#include <platform/trade/records/Unit.hpp>
#include <platform/trade/records/Warehouse.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace platform;
using kernel::Decimal;
using kernel::FieldKey;
using kernel::Record;
using kernel::Uuid;
using trade::Product;
using trade::Receipt;
using trade::Unit;
using trade::Warehouse;

namespace {

constexpr FieldKey<Decimal> kPrice{"price"};

kernel::Schema schemaOf(const kernel::Module& tradeModule) {
    // Схема хранит ссылки на модули, tradeModule тоже должен жить дольше неё.
    static const kernel::PlatformModule platformModule{};
    return kernel::buildSchema({&platformModule, &tradeModule});
}

void setFirstPrice(Record& receipt, FieldKey<Decimal> price, Decimal value) {
    kernel::TablePart& lines = receipt.tablePart(Receipt::Line::kPartName);
    kernel::Row* line = lines.findRow(lines.rows().at(0).id());
    ASSERT_NE(line, nullptr);
    line->set(price, value);
}

// Работает с базой, как администратор: командами platform_server из пакета платформы. У каждого
// теста своя база и свои настройки сервера.
class TradeServerTest : public ::testing::Test {
protected:
    void SetUp() override {
        const char* address = std::getenv("PLATFORM_TEST_POSTGRES");
        if (address == nullptr) {
            GTEST_SKIP() << "не задана переменная PLATFORM_TEST_POSTGRES";
        }
        address_ = address;
        std::filesystem::create_directories(folder_ / "infobases");
        std::ofstream(folder_ / "infobases" / (name_ + ".conf")) << "modules = trade\n";
    }

    void TearDown() override {
        if (created_) {
            server("drop-infobase " + name_ + " --allow-data-loss");
        }
        std::filesystem::remove_all(folder_);
    }

    void useModules(const std::string& folder) {
        std::ofstream(folder_ / "server.conf")
            << "postgres = " << address_ << "\nmodules_dir = " << folder << '\n';
    }

    void createInfobase() {
        server("create-infobase " + name_);
        created_ = true;
    }

    // Возвращает вывод команды. Неудача - исключение: дальше проверять нечего.
    std::string server(const std::string& command) {
        const std::string line = std::string("'") + PLATFORM_SERVER + "' --config '" +
                                 (folder_ / "server.conf").string() + "' " + command + " 2>&1";
        std::string output;
        FILE* pipe = popen(line.c_str(), "r");
        if (pipe == nullptr) {
            throw std::runtime_error("не запустить " + line);
        }
        std::array<char, 4096> buffer{};
        while (std::fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
            output += buffer.data();
        }
        if (pclose(pipe) != 0) {
            throw std::runtime_error(line + '\n' + output);
        }
        return output;
    }

    std::unique_ptr<storage::Connection> connect() const {
        return storage::DatabaseServer::create(storage::DatabaseEngine::PostgreSql, address_)
            ->connect("infobase_" + name_);
    }

    std::string query(const std::string& sql) const {
        return connect()->begin()->query(sql).at(0).at(0).value_or("NULL");
    }

    // Имя, которого точно нет у других тестов и запусков.
    const std::string name_ = uniqueName();

private:
    static std::string uniqueName() {
        std::string id = Uuid::generateV7().toString();
        id.erase(std::remove(id.begin(), id.end(), '-'), id.end());
        return "test_" + id;
    }

    const std::filesystem::path folder_ = std::filesystem::temp_directory_path() / name_;
    std::string address_;
    bool created_ = false;
};

// Записи базы в одной транзакции. Без commit() изменения откатываются.
class Records {
public:
    Records(std::unique_ptr<storage::Connection> connection, const kernel::Schema& schema)
        : connection_(std::move(connection)), transaction_(connection_->begin()),
          storage_(*transaction_, connection_->dialect(), schema) {}

    Record load(std::string_view record, const Uuid& id) {
        return storage_.load(record, id).value();
    }

    void save(std::vector<const Record*> records) {
        kernel::Commit commit{Uuid::generateV7()};
        for (const Record* record : records) {
            commit.changes.push_back(record->collectChanges());
        }
        storage_.save(commit, kernel::kAdministratorUserId, {});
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
TEST_F(TradeServerTest, UpgradeAndRollbackKeepDataAndHistory) {
    const trade::TradeVersion1 version1;
    const kernel::Schema first = schemaOf(version1);
    const kernel::DynamicLibrary library(MODULES_DIR "/trade/libplatform_trade.so");
    const kernel::Schema second =
        schemaOf(*library.function<const kernel::Module*()>("platform_shared_module_trade")());
    const auto open = [this](const std::string& modules) {
        useModules(modules);
        const std::string output = server("update-infobase " + name_);
        EXPECT_NE(output.find(name_ + ": готова"), std::string::npos) << output;
    };
    useModules(VERSION1_MODULES_DIR);
    createInfobase();

    // Версия 1: поступление и исправление цены.
    Uuid receiptId;
    {
        Records records(connect(), first);
        Record unit = Record::create(first.get(Unit::kRecordName));
        unit.set(Unit::kTitle, "шт");
        Record product = Record::create(first.get(Product::kRecordName));
        product.set(Product::kTitle, "Болт М8х40");
        product.set(Product::kUnit, unit.id());
        Record receipt = Record::create(first.get(Receipt::kRecordName));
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
    open(MODULES_DIR);
    {
        Records records(connect(), second);
        EXPECT_EQ(records.pricesByVersion(receiptId, Receipt::Line::kPurchasePrice),
                  "12.50, 11.90");
        Record receipt = records.load(Receipt::kRecordName, receiptId);
        receipt.set(Receipt::kComment, "Склад указан при изменении");
        EXPECT_THROW(records.save({&receipt}), storage::ValidationFailed);
    }
    {
        Records records(connect(), second);
        Record warehouse = Record::create(second.get(Warehouse::kRecordName));
        warehouse.set(Warehouse::kTitle, "Основной склад");
        Record receipt = records.load(Receipt::kRecordName, receiptId);
        receipt.set(Receipt::kWarehouse, warehouse.id());
        records.save({&warehouse, &receipt});
        records.commit();
    }

    // Снова версия 1: цена под прежним именем, склад в удалённом. Версия 1 тоже меняет цену.
    open(VERSION1_MODULES_DIR);
    {
        Records records(connect(), first);
        EXPECT_EQ(records.pricesByVersion(receiptId, kPrice), "12.50, 11.90, 11.90");
        Record receipt = records.load(Receipt::kRecordName, receiptId);
        setFirstPrice(receipt, kPrice, Decimal(1150, 2));
        records.save({&receipt});
        records.commit();
    }
    EXPECT_EQ(query("SELECT count(*) FROM trade_receipt WHERE warehouse__deleted IS NOT "
                    "NULL"),
              "1");

    // И снова версия 2: склад вернулся, вся история цены под новым именем.
    open(MODULES_DIR);
    {
        Records records(connect(), second);
        EXPECT_EQ(records.pricesByVersion(receiptId, Receipt::Line::kPurchasePrice),
                  "12.50, 11.90, 11.90, 11.50");
    }
    EXPECT_EQ(query("SELECT w.title FROM trade_receipt r "
                    "JOIN trade_warehouse w ON w.id = r.warehouse"),
              "Основной склад");
    EXPECT_EQ(query("SELECT string_agg(DISTINCT column_name, ', ') "
                    "FROM platform_change_value WHERE table_name = 'trade_receipt__lines'"),
              "purchase_price");
    EXPECT_EQ(query("SELECT count(*) FROM platform__deleted"), "0");
}

// Демо-данные модуля сохраняются обычным сохранением: с версиями, журналом и историей.
TEST_F(TradeServerTest, DemoDataIsSaved) {
    useModules(MODULES_DIR);
    createInfobase();
    const std::string output = server("add-demo-data " + name_);
    EXPECT_NE(output.find("сохранений: 9\n"), std::string::npos) << output;
    EXPECT_EQ(query("SELECT count(*) FROM trade_product"), "5");
    EXPECT_EQ(query("SELECT count(*) FROM trade_receipt__lines"), "6");
    EXPECT_EQ(query("SELECT string_agg(version || ' ' || deleted, ', ' ORDER BY id) "
                    "FROM trade_receipt"),
              "3 false, 1 false, 2 true");
    // Цена удалённой строки и новая цена болта.
    EXPECT_EQ(query("SELECT count(*) FROM platform_change_value "
                    "WHERE table_name = 'trade_receipt__lines' "
                    "AND column_name = 'purchase_price'"),
              "2");
}
