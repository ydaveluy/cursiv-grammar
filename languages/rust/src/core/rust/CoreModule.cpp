// Installs the services of the rust language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "rust/CoreServices.hpp"
#include "rust/generated/Rust/Module.hpp"
#include "rust/validation/RustValidator.hpp"

namespace rust {

void install_core_module(RustCoreServices& services) {
  rust::generated::Rust::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace rust
