// Installs the services of the zig language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "zig/CoreServices.hpp"
#include "zig/generated/Zig/Module.hpp"
#include "zig/validation/ZigValidator.hpp"

namespace zig {

void install_core_module(ZigCoreServices& services) {
  zig::generated::Zig::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace zig
