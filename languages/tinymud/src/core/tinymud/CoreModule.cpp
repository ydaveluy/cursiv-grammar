// Installs the services of the tinymud language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "tinymud/CoreServices.hpp"
#include "tinymud/generated/Tinymud/Module.hpp"
#include "tinymud/validation/TinymudValidator.hpp"

namespace tinymud {

void install_core_module(TinymudCoreServices& services) {
  tinymud::generated::Tinymud::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace tinymud
