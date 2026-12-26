#include <platform/storage/ModuleEntry.hpp>
#include <platform/trade/TradeServerModule.hpp>

// Общая часть - в своей библиотеке, из неё видна только эта точка входа.
extern "C" const platform::kernel::Module* platform_shared_module_trade();

namespace platform::trade {

const kernel::Module& TradeServerModule::shared() const {
    return *platform_shared_module_trade();
}

} // namespace platform::trade

PLATFORM_SERVER_MODULE(trade, platform::trade::TradeServerModule)
