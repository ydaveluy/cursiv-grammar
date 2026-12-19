// Installs the services of the pddl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "pddl/CoreServices.hpp"
#include "pddl/generated/Pddl/Module.hpp"
#include "pddl/validation/PddlValidator.hpp"

namespace pddl {

void install_core_module(PddlCoreServices& services) {
  pddl::generated::Pddl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace pddl
