// Installs the services of the langium language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "langium/CoreServices.hpp"
#include "langium/generated/Langium/Module.hpp"
#include "langium/validation/LangiumValidator.hpp"

namespace langium {

void install_core_module(LangiumCoreServices& services) {
  langium::generated::Langium::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace langium
