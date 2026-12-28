#include <platform/acme/AcmeServerModule.hpp>
#include <platform/storage/ModuleEntry.hpp>

// Общая часть - в своей библиотеке, из неё видна только эта точка входа.
extern "C" const platform::kernel::Module* platform_shared_module_acme();

namespace platform::acme {

const kernel::Module& AcmeServerModule::shared() const {
    return *platform_shared_module_acme();
}

// Колонку скидки сервер добавит сам. Здесь версия данных и обработчики того, что не сводится к
// одному полю: пока их нет.
storage::ModuleUpdates AcmeServerModule::updates() const {
    return {"acme", 1, {}};
}

} // namespace platform::acme

PLATFORM_SERVER_MODULE(acme, platform::acme::AcmeServerModule)
