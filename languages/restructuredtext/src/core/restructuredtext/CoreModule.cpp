// Installs the services of the restructuredtext language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "restructuredtext/CoreServices.hpp"
#include "restructuredtext/generated/Restructuredtext/Module.hpp"
#include "restructuredtext/validation/RestructuredtextValidator.hpp"

namespace restructuredtext {

void install_core_module(RestructuredtextCoreServices& services) {
  restructuredtext::generated::Restructuredtext::installGeneratedModule(
      services);
  register_validation_checks(services);
}

}  // namespace restructuredtext
