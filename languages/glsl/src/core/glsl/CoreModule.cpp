// Installs the services of the glsl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "glsl/CoreServices.hpp"
#include "glsl/generated/Glsl/Module.hpp"
#include "glsl/validation/GlslValidator.hpp"

namespace glsl {

void install_core_module(GlslCoreServices& services) {
  glsl::generated::Glsl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace glsl
