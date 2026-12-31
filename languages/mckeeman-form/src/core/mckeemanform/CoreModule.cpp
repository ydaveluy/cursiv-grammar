// Installs the services of the mckeemanform language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "mckeemanform/CoreServices.hpp"
#include "mckeemanform/generated/MckeemanForm/Module.hpp"
#include "mckeemanform/references/MckeemanFormScopeProvider.hpp"
#include "mckeemanform/validation/MckeemanFormValidator.hpp"

namespace mckeemanform {

void install_core_module(MckeemanFormCoreServices& services) {
  mckeemanform::generated::MckeemanForm::installGeneratedModule(services);
  services.scopeProvider =
      std::make_unique<MckeemanFormScopeProvider>(services);
  register_validation_checks(services);
}

}  // namespace mckeemanform
