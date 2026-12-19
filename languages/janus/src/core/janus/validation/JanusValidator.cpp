#include "janus/validation/JanusValidator.hpp"

#include <memory>

#include "janus/CoreServices.hpp"

namespace janus {

void register_validation_checks(JanusCoreServices& services) {
  services.validator = std::make_unique<const JanusValidator>(services);
}

}  // namespace janus
