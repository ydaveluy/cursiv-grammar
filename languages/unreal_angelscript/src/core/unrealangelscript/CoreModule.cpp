// Installs the services of the unrealangelscript language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "unrealangelscript/CoreServices.hpp"
#include "unrealangelscript/generated/UnrealAngelscript/Module.hpp"
#include "unrealangelscript/validation/UnrealAngelscriptValidator.hpp"

namespace unrealangelscript {

void install_core_module(UnrealAngelscriptCoreServices& services) {
  unrealangelscript::generated::UnrealAngelscript::installGeneratedModule(
      services);
  register_validation_checks(services);
}

}  // namespace unrealangelscript
