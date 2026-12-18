#include <platform/trade/TradeModule.hpp>
#include <platform/trade/TradeServerModule.hpp>

namespace platform::trade {

const kernel::Module& TradeServerModule::shared() const {
    static const TradeModule instance{};
    return instance;
}

} // namespace platform::trade
