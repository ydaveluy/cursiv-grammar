// Installs the services of the javadoc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "javadoc/CoreServices.hpp"
#include "javadoc/validation/JavadocValidator.hpp"
#include "javadoc/generated/Javadoc/Module.hpp"

namespace javadoc {

void install_core_module(JavadocCoreServices& services) {
  javadoc::generated::Javadoc::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace javadoc
