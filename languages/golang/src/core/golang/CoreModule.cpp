// Installs the services of the golang language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "golang/CoreServices.hpp"
#include "golang/generated/Golang/Module.hpp"
#include "golang/validation/GolangValidator.hpp"

namespace golang {

void install_core_module(GolangCoreServices& services) {
  golang::generated::Golang::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace golang
