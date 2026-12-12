// Installs the services of the squirrel language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "squirrel/CoreServices.hpp"
#include "squirrel/validation/SquirrelValidator.hpp"
#include "squirrel/generated/Squirrel/Module.hpp"

namespace squirrel {

void install_core_module(SquirrelCoreServices& services) {
  squirrel::generated::Squirrel::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace squirrel
