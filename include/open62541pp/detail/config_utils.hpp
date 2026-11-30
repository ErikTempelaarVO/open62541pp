#pragma once

#include <memory>
#include <utility>  // move, forward

#include "open62541pp/config.hpp"
#include "open62541pp/detail/open62541/common.h"
#include "open62541pp/exception.hpp"
#include "open62541pp/plugin/log_default.hpp"

namespace opcua::detail {

/**
 * Run a default config setup function (e.g. `UA_ClientConfig_setDefault`) with an optional
 * custom log function.
 *
 * Since open62541 v1.1, the setup functions only create the default stdout logger if no logger is
 * set. The custom logger is therefore installed before setup to also receive the messages logged
 * during setup.
 * In v1.0, the setup functions always overwrite the logger, so the custom logger can only be
 * installed afterwards.
 *
 * @param config Config wrapper (ClientConfig or ServerConfig)
 * @param func Optional log function, the default logger is used if empty
 * @param setup Callable returning the `UA_StatusCode` of the setup function
 * @exception BadStatus If the logger could not be allocated or the setup function fails
 */
template <typename Config, typename Setup>
void setupConfigWithLogger(Config& config, LogFunction func, Setup&& setup) {
#if UAPP_OPEN62541_VER_GE(1, 4)
    // logger is stored as a pointer, allocate it (freed by the config clear function)
    if (func) {
        auto adapter = std::make_unique<LoggerDefault>(std::move(func));
        auto* logger = static_cast<UA_Logger*>(UA_malloc(sizeof(UA_Logger)));  // NOLINT
        if (logger == nullptr) {
            throw BadStatus{UA_STATUSCODE_BADOUTOFMEMORY};
        }
        *logger = adapter.release()->create(true);
        config.handle()->logging = logger;
    }
    throwIfBad(std::forward<Setup>(setup)());
#elif UAPP_OPEN62541_VER_GE(1, 1)
    // logger is embedded in the config and preserved by the setup functions
    config.setLogger(std::move(func));  // no-op if func is empty
    throwIfBad(std::forward<Setup>(setup)());
#else
    // logger is embedded in the config and overwritten by the setup functions
    throwIfBad(std::forward<Setup>(setup)());
    config.setLogger(std::move(func));  // no-op if func is empty
#endif
}

}  // namespace opcua::detail
