// Installs the services of the terraform language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "terraform/CoreServices.hpp"
#include "terraform/generated/Terraform/Module.hpp"
#include "terraform/validation/TerraformValidator.hpp"

namespace terraform {

void install_core_module(TerraformCoreServices& services) {
  terraform::generated::Terraform::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace terraform
