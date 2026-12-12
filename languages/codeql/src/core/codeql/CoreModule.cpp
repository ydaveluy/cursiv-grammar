// Installs the services of the codeql language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "codeql/CoreServices.hpp"
#include "codeql/validation/CodeqlValidator.hpp"
#include "codeql/generated/Codeql/Module.hpp"

namespace codeql {

void install_core_module(CodeqlCoreServices& services) {
  codeql::generated::Codeql::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace codeql
