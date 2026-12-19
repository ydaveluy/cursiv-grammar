// Installs the services of the peoplecode language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "peoplecode/CoreServices.hpp"
#include "peoplecode/generated/Peoplecode/Module.hpp"
#include "peoplecode/validation/PeoplecodeValidator.hpp"

namespace peoplecode {

void install_core_module(PeoplecodeCoreServices& services) {
  peoplecode::generated::Peoplecode::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace peoplecode
