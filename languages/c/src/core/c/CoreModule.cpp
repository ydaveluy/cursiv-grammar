// Installs the services of the c language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "c/CoreServices.hpp"
#include "c/references/CScopeComputation.hpp"
#include "c/validation/CValidator.hpp"
#include "c/generated/C/Module.hpp"

namespace c {

void install_core_module(CCoreServices& services) {
  c::generated::C::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<CScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace c
