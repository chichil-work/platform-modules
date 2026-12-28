#include <platform/kernel/ModuleEntry.hpp>
#include <platform/kernel/PlatformModule.hpp>
#include <platform/trade/TradeModule.hpp>

#include <string>

namespace platform::trade {

kernel::ModuleDescriptor TradeModule::descriptor() const {
    return {std::string(kTradeModuleName), {std::string(kernel::kPlatformModuleName)}, "Торговля"};
}

// records() создаёт CMake по файлам shared/src/records (D-056).

} // namespace platform::trade

PLATFORM_SHARED_MODULE(trade, platform::trade::TradeModule)
