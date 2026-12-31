// Installs the services of the redis language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "redis/CoreServices.hpp"
#include "redis/generated/Redis/Module.hpp"
#include "redis/validation/RedisValidator.hpp"

namespace redis {

void install_core_module(RedisCoreServices& services) {
  redis::generated::Redis::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace redis
