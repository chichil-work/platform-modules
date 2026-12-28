#pragma once

#include <platform/storage/ServerModule.hpp>

namespace platform::acme {

class AcmeServerModule final : public storage::ServerModule {
public:
    const kernel::Module& shared() const override;
    storage::ModuleUpdates updates() const override;
};

} // namespace platform::acme
