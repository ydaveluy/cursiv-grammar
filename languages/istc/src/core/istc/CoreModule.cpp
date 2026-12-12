// Installs the services of the istc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "istc/CoreServices.hpp"
#include "istc/validation/IstcValidator.hpp"
#include "istc/generated/Istc/Module.hpp"

namespace istc {

void install_core_module(IstcCoreServices& services) {
  istc::generated::Istc::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace istc
