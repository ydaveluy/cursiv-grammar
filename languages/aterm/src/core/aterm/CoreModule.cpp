// Installs the services of the aterm language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "aterm/CoreServices.hpp"
#include "aterm/validation/AtermValidator.hpp"
#include "aterm/generated/Aterm/Module.hpp"

namespace aterm {

void install_core_module(AtermCoreServices& services) {
  aterm::generated::Aterm::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace aterm
