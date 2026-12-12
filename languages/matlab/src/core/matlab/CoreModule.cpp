// Installs the services of the matlab language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "matlab/CoreServices.hpp"
#include "matlab/validation/MatlabValidator.hpp"
#include "matlab/generated/Matlab/Module.hpp"

namespace matlab {

void install_core_module(MatlabCoreServices& services) {
  matlab::generated::Matlab::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace matlab
