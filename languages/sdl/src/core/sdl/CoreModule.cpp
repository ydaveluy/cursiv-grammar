// Installs the services of the sdl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "sdl/CoreServices.hpp"
#include "sdl/generated/Sdl/Module.hpp"
#include "sdl/validation/SdlValidator.hpp"

namespace sdl {

void install_core_module(SdlCoreServices& services) {
  sdl::generated::Sdl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace sdl
