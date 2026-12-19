// Installs the services of the antlr language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "antlr/CoreServices.hpp"
#include "antlr/generated/Antlr/Module.hpp"
#include "antlr/validation/AntlrValidator.hpp"

namespace antlr {

void install_core_module(AntlrCoreServices& services) {
  antlr::generated::Antlr::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace antlr
