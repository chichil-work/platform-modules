#include <platform/trade/TradeModule.hpp>
#include <platform/trade/TradeServerModule.hpp>

#include <string>

namespace platform::trade {

storage::ModuleUpdates TradeServerModule::updates() const {
    return {std::string(kTradeModuleName), 2, {}};
}

} // namespace platform::trade
