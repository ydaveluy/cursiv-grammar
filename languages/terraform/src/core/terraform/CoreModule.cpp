// Installs the services of the terraform language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "terraform/CoreServices.hpp"
#include "terraform/generated/Terraform/Module.hpp"
#include "terraform/validation/TerraformValidator.hpp"

namespace terraform {

void install_core_module(TerraformCoreServices& services) {
  terraform::generated::Terraform::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace terraform
