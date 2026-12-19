// Installs the services of the ebnf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "ebnf/CoreServices.hpp"
#include "ebnf/generated/Ebnf/Module.hpp"
#include "ebnf/validation/EbnfValidator.hpp"

namespace ebnf {

void install_core_module(EbnfCoreServices& services) {
  ebnf::generated::Ebnf::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace ebnf
