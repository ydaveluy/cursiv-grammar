// Installs the services of the algol60 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "algol60/CoreServices.hpp"
#include "algol60/validation/Algol60Validator.hpp"
#include "algol60/generated/Algol60/Module.hpp"

namespace algol60 {

void install_core_module(Algol60CoreServices& services) {
  algol60::generated::Algol60::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace algol60
