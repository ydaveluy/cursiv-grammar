// Installs the services of the objc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "objc/CoreServices.hpp"
#include "objc/generated/Objc/Module.hpp"
#include "objc/validation/ObjcValidator.hpp"

namespace objc {

void install_core_module(ObjcCoreServices& services) {
  objc::generated::Objc::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace objc
