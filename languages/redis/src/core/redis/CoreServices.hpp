// The services of the redis language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "redis/validation/RedisValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace redis {

struct RedisSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct RedisCoreServices : cursiv::CoreServicesFor<RedisSharedCoreServices> {
  std::unique_ptr<const RedisValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(RedisCoreServices& services);

}  // namespace redis
