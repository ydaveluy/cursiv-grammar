// Installs the services of the tiny language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "tiny/CoreServices.hpp"
#include "tiny/validation/TinyValidator.hpp"
#include "tiny/generated/Tiny/Module.hpp"

namespace tiny {

void install_core_module(TinyCoreServices& services) {
  tiny::generated::Tiny::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace tiny
