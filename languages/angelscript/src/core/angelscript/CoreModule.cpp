// Installs the services of the angelscript language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "angelscript/CoreServices.hpp"
#include "angelscript/validation/AngelscriptValidator.hpp"
#include "angelscript/generated/Angelscript/Module.hpp"

namespace angelscript {

void install_core_module(AngelscriptCoreServices& services) {
  angelscript::generated::Angelscript::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace angelscript
