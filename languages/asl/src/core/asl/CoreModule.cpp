// Installs the services of the asl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "asl/CoreServices.hpp"
#include "asl/generated/Asl/Module.hpp"
#include "asl/validation/AslValidator.hpp"

namespace asl {

void install_core_module(AslCoreServices& services) {
  asl::generated::Asl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace asl
