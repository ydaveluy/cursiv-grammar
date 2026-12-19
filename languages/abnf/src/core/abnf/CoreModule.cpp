// Installs the services of the abnf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "abnf/CoreServices.hpp"
#include "abnf/generated/Abnf/Module.hpp"
#include "abnf/validation/AbnfValidator.hpp"

namespace abnf {

void install_core_module(AbnfCoreServices& services) {
  abnf::generated::Abnf::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace abnf
