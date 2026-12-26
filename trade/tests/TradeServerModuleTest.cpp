#include <platform/kernel/DynamicLibrary.hpp>
#include <platform/kernel/Error.hpp>
#include <platform/kernel/Module.hpp>
#include <platform/kernel/PlatformModule.hpp>
#include <platform/storage/ModuleEntry.hpp>
#include <platform/storage/RecordStorage.hpp>

#include <gtest/gtest.h>

#include <string>
#include <vector>

using namespace platform;

// Серверная часть загружает свою общую часть сама: она рядом.
TEST(TradeServerModule, WorksFromLoadedLibrary) {
    const kernel::DynamicLibrary library(PLATFORM_TRADE_SERVER_LIBRARY);
    const storage::ModuleEntry* entry =
        library.function<const storage::ModuleEntry*()>("platform_module_entry_trade")();
    ASSERT_NE(entry, nullptr);
    EXPECT_EQ(std::string(entry->name), "trade");
    EXPECT_EQ(entry->module->updates().module, "trade");

    const kernel::PlatformModule platformModule{};
    const kernel::Schema schema = kernel::buildSchema({&platformModule, &entry->module->shared()});
    const std::vector<storage::AuthoredCommit> demoData = entry->module->demoData(schema);
    ASSERT_FALSE(demoData.empty());
    EXPECT_EQ(demoData.front().commit.changes.front().record, "trade_unit");

    // Исключение kernel проходит через код модуля.
    EXPECT_THROW(entry->module->demoData(kernel::buildSchema({&platformModule})),
                 kernel::KernelError);
}
