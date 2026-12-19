// Installs the services of the bnf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "bnf/CoreServices.hpp"
#include "bnf/generated/Bnf/Module.hpp"
#include "bnf/validation/BnfValidator.hpp"

namespace bnf {

void install_core_module(BnfCoreServices& services) {
  bnf::generated::Bnf::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace bnf
