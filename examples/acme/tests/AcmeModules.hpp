#pragma once

#include <platform/kernel/DynamicLibrary.hpp>
#include <platform/kernel/Module.hpp>
#include <platform/kernel/PlatformModule.hpp>

#include <string>

// Схема базы, в которой включены trade и acme. Модули загружены из своих библиотек.
inline platform::kernel::Schema acmeSchema() {
    using platform::kernel::Module;
    // Windows не ставит перед именем библиотеки lib.
    const auto load = [](const std::string& folder, const std::string& name) {
#ifdef _WIN32
        const std::string file = folder + "/platform_" + name + ".dll";
#else
        const std::string file = folder + "/libplatform_" + name + ".so";
#endif
        const platform::kernel::DynamicLibrary library(file);
        return library.function<const Module*()>(("platform_shared_module_" + name).c_str())();
    };
    // Схема хранит ссылки на модули.
    static const platform::kernel::PlatformModule platformModule{};
    return platform::kernel::buildSchema(
        {&platformModule, load(TRADE_DIR, "trade"), load(ACME_DIR, "acme")});
}
