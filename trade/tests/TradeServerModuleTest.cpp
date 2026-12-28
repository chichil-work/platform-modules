#include <platform/kernel/DynamicLibrary.hpp>
#include <platform/kernel/Error.hpp>
#include <platform/kernel/Module.hpp>
#include <platform/kernel/PlatformModule.hpp>
#include <platform/storage/RecordStorage.hpp>
#include <platform/storage/Reorganization.hpp>
#include <platform/storage/ServerModule.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

using namespace platform;

// Серверная часть загружает свою общую часть сама: она рядом.
TEST(TradeServerModule, WorksFromLoadedLibrary) {
    const kernel::DynamicLibrary library(MODULES_DIR "/trade/libplatform_trade_server.so");
    const storage::ServerModule* module =
        library.function<const storage::ServerModule*()>("platform_server_module_trade")();
    ASSERT_NE(module, nullptr);
    EXPECT_EQ(module->updates().module, "trade");

    const kernel::PlatformModule platformModule{};
    const kernel::Schema schema = kernel::buildSchema({&platformModule, &module->shared()});
    const std::vector<storage::AuthoredCommit> demoData = module->demoData(schema);
    ASSERT_FALSE(demoData.empty());
    EXPECT_EQ(demoData.front().commit.changes.front().record, "trade_unit");

    // Прежние имена выпущенных полей не убираются: по ним находят историю (D-049).
    const std::vector<storage::RenameHint> hints = storage::renameHints(schema);
    const storage::RenameHint price{"trade_receipt__lines", "price", "purchase_price"};
    EXPECT_NE(std::find(hints.begin(), hints.end(), price), hints.end());

    // Исключение kernel проходит через код модуля.
    EXPECT_THROW(module->demoData(kernel::buildSchema({&platformModule})), kernel::KernelError);
}
