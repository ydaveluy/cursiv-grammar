// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "redis/CoreServices.hpp"

namespace redis {

struct RedisSharedServices : RedisSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct RedisServices final
    : cursiv::LspServicesFor<RedisCoreServices, RedisSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace redis
