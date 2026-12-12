// Installs the services of the stringtemplate language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "stringtemplate/CoreServices.hpp"
#include "stringtemplate/validation/StringtemplateValidator.hpp"
#include "stringtemplate/generated/Stringtemplate/Module.hpp"

namespace stringtemplate {

void install_core_module(StringtemplateCoreServices& services) {
  stringtemplate::generated::Stringtemplate::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace stringtemplate
