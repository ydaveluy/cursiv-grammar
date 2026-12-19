// Installs the services of the clu language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "clu/CoreServices.hpp"
#include "clu/generated/Clu/Module.hpp"
#include "clu/validation/CluValidator.hpp"

namespace clu {

void install_core_module(CluCoreServices& services) {
  clu::generated::Clu::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace clu
