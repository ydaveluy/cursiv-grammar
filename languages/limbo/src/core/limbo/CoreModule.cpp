// Installs the services of the limbo language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "limbo/CoreServices.hpp"
#include "limbo/validation/LimboValidator.hpp"
#include "limbo/generated/Limbo/Module.hpp"

namespace limbo {

void install_core_module(LimboCoreServices& services) {
  limbo::generated::Limbo::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace limbo
