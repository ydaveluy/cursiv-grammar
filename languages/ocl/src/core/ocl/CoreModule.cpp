// Installs the services of the ocl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "ocl/CoreServices.hpp"
#include "ocl/validation/OclValidator.hpp"
#include "ocl/generated/Ocl/Module.hpp"

namespace ocl {

void install_core_module(OclCoreServices& services) {
  ocl::generated::Ocl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace ocl
