// Installs the services of the pddl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "pddl/CoreServices.hpp"
#include "pddl/generated/Pddl/Module.hpp"
#include "pddl/references/PddlScopeComputation.hpp"
#include "pddl/references/PddlScopeProvider.hpp"
#include "pddl/validation/PddlDocumentValidator.hpp"
#include "pddl/validation/PddlValidator.hpp"

namespace pddl {

void install_core_module(PddlCoreServices& services) {
  pddl::generated::Pddl::installGeneratedModule(services);
  services.scopeComputation = std::make_unique<PddlScopeComputation>(services);
  services.scopeProvider = std::make_unique<PddlScopeProvider>(services);
  services.documentValidator =
      std::make_unique<PddlDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace pddl
