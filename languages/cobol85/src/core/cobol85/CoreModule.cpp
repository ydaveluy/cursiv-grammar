// Installs the services of the cobol85 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "cobol85/CoreServices.hpp"
#include "cobol85/generated/Cobol85/Module.hpp"
#include "cobol85/validation/Cobol85Validator.hpp"

namespace cobol85 {

void install_core_module(Cobol85CoreServices& services) {
  cobol85::generated::Cobol85::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace cobol85
