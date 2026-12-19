// Installs the services of the smalltalk language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "smalltalk/CoreServices.hpp"
#include "smalltalk/generated/Smalltalk/Module.hpp"
#include "smalltalk/validation/SmalltalkValidator.hpp"

namespace smalltalk {

void install_core_module(SmalltalkCoreServices& services) {
  smalltalk::generated::Smalltalk::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace smalltalk
