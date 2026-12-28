#include <platform/storage/ModuleEntry.hpp>
#include <platform/storage/ServerModule.hpp>

extern "C" const platform::kernel::Module* platform_shared_module_trade();

namespace platform::trade {

class TradeVersion1Server final : public storage::ServerModule {
public:
    const kernel::Module& shared() const override { return *platform_shared_module_trade(); }
    storage::ModuleUpdates updates() const override { return {"trade", 1, {}}; }
};

} // namespace platform::trade

PLATFORM_SERVER_MODULE(trade, platform::trade::TradeVersion1Server)
