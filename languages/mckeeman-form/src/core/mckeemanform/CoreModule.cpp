// Installs the services of the mckeemanform language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "mckeemanform/CoreServices.hpp"
#include "mckeemanform/validation/MckeemanFormValidator.hpp"
#include "mckeemanform/generated/MckeemanForm/Module.hpp"

namespace mckeemanform {

void install_core_module(MckeemanFormCoreServices& services) {
  mckeemanform::generated::MckeemanForm::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace mckeemanform
