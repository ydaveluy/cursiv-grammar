// Installs the services of the graphemes language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "graphemes/CoreServices.hpp"
#include "graphemes/validation/GraphemesValidator.hpp"
#include "graphemes/generated/Graphemes/Module.hpp"

namespace graphemes {

void install_core_module(GraphemesCoreServices& services) {
  graphemes::generated::Graphemes::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace graphemes
