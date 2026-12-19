// Installs the services of the miniscript language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "miniscript/CoreServices.hpp"
#include "miniscript/generated/Miniscript/Module.hpp"
#include "miniscript/validation/MiniscriptValidator.hpp"

namespace miniscript {

void install_core_module(MiniscriptCoreServices& services) {
  miniscript::generated::Miniscript::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace miniscript
