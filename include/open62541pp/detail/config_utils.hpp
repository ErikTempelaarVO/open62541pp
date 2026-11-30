#pragma once

#include <memory>
#include <new>  // bad_alloc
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
 * Since open62541 v1.4, the logger is stored as a pointer and the setup functions only create the
 * default stdout logger if none is set. The custom logger is therefore installed before setup to
 * also receive messages logged during setup.
 * Older versions embed the logger in the config and overwrite it during setup, so the custom logger
 * can only be installed afterwards.
 *
 * @param config Config wrapper (ClientConfig or ServerConfig)
 * @param func Optional log function, the default logger is used if empty
 * @param setup Callable returning the `UA_StatusCode` of the setup function
 */
template <typename Config, typename Setup>
void setupConfigWithLogger(Config& config, LogFunction func, Setup&& setup) {
#if UAPP_OPEN62541_VER_GE(1, 4)
    if (func) {
        auto adapter = std::make_unique<LoggerDefault>(std::move(func));
        auto* logger = static_cast<UA_Logger*>(UA_malloc(sizeof(UA_Logger)));  // NOLINT
        if (logger == nullptr) {
            throw std::bad_alloc{};
        }
        *logger = adapter.release()->create(true);
        config.handle()->logging = logger;  // freed by config clear function
    }
    throwIfBad(std::forward<Setup>(setup)());
#else
    throwIfBad(std::forward<Setup>(setup)());
    config.setLogger(std::move(func));  // no-op if func is empty
#endif
}

}  // namespace opcua::detail
