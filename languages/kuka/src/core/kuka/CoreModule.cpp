// Installs the services of the kuka language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "kuka/CoreServices.hpp"
#include "kuka/generated/Kuka/Module.hpp"
#include "kuka/validation/KukaValidator.hpp"

namespace kuka {

void install_core_module(KukaCoreServices& services) {
  kuka::generated::Kuka::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace kuka
