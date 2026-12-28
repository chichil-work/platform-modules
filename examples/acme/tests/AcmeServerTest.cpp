#include "AcmeModules.hpp"
#include <platform/acme/ProductFields.hpp>
#include <platform/kernel/Record.hpp>
#include <platform/storage/DatabaseServer.hpp>
#include <platform/storage/RecordStorage.hpp>
#include <platform/trade/records/Product.hpp>
#include <platform/trade/records/Unit.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

using namespace platform;
using acme::kDiscount;
using kernel::Decimal;
using kernel::Record;
using trade::Product;
using trade::Unit;

namespace {

// Временная база с модулями trade и acme. Создаёт и удаляет её сервер из пакета платформы.
class AcmeServer : public ::testing::Test {
protected:
    void SetUp() override {
        const char* address = std::getenv("PLATFORM_TEST_POSTGRES");
        if (address == nullptr) {
            GTEST_SKIP() << "не задана переменная PLATFORM_TEST_POSTGRES";
        }
        // Каталог модулей, каким он будет после установки.
        const std::filesystem::path modules = folder_ / "modules";
        std::filesystem::create_directories(modules);
        std::filesystem::copy(TRADE_DIR, modules / "trade");
        std::filesystem::copy(ACME_DIR, modules / "acme");
        std::filesystem::create_directories(folder_ / "infobases");
        std::ofstream(folder_ / "infobases" / (name_ + ".conf")) << "modules = trade, acme\n";
        std::ofstream(folder_ / "server.conf")
            << "postgres = " << address << "\nmodules_dir = " << modules.string() << '\n';
        ASSERT_EQ(server("create-infobase " + name_), 0);
        created_ = true;
        connection_ = storage::DatabaseServer::create(storage::DatabaseEngine::PostgreSql, address)
                          ->connect("infobase_" + name_);
    }

    void TearDown() override {
        connection_.reset();
        if (created_) {
            EXPECT_EQ(server("drop-infobase " + name_ + " --allow-data-loss"), 0);
        }
        std::filesystem::remove_all(folder_);
    }

    void save(const std::vector<const Record*>& records) {
        kernel::Commit commit{kernel::Uuid::generateV7()};
        for (const Record* record : records) {
            commit.changes.push_back(record->collectChanges());
        }
        const std::unique_ptr<storage::Transaction> transaction = connection_->begin();
        storage::RecordStorage(*transaction, connection_->dialect(), schema_)
            .save(commit, kernel::kAdministratorUserId, {});
        transaction->commit();
    }

    const kernel::Schema schema_ = acmeSchema();
    std::unique_ptr<storage::Connection> connection_;

private:
    int server(const std::string& command) const {
        const std::string line = std::string("'") + PLATFORM_SERVER + "' --config '" +
                                 (folder_ / "server.conf").string() + "' " + command;
        return std::system(line.c_str());
    }

    static std::string uniqueName() {
        std::string id = kernel::Uuid::generateV7().toString();
        id.erase(std::remove(id.begin(), id.end(), '-'), id.end());
        return "test_" + id;
    }

    const std::string name_ = uniqueName();
    const std::filesystem::path folder_ = std::filesystem::temp_directory_path() / name_;
    bool created_ = false;
};

} // namespace

TEST_F(AcmeServer, RejectsLargeDiscount) {
    Record unit = Record::create(schema_.get(Unit::kRecordName));
    unit.set(Unit::kTitle, "шт");
    Record product = Record::create(schema_.get(Product::kRecordName));
    product.set(Product::kTitle, "Болт");
    product.set(Product::kUnit, unit.id());

    product.set(kDiscount, Decimal(25));
    EXPECT_THROW(save({&unit, &product}), storage::ValidationFailed);

    product.set(kDiscount, Decimal(20));
    save({&unit, &product});
    EXPECT_EQ(connection_->begin()
                  ->query("SELECT string_agg(acme_discount::text, ', ') FROM trade_product")
                  .at(0)
                  .at(0),
              "20.00");
}
