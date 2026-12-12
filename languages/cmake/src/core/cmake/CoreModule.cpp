// Installs the services of the cmake language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "cmake/CoreServices.hpp"
#include "cmake/validation/CmakeValidator.hpp"
#include "cmake/generated/Cmake/Module.hpp"

namespace cmake {

void install_core_module(CmakeCoreServices& services) {
  cmake::generated::Cmake::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace cmake
