// Installs the services of the mumps language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "mumps/CoreServices.hpp"
#include "mumps/generated/Mumps/Module.hpp"
#include "mumps/validation/MumpsValidator.hpp"

namespace mumps {

void install_core_module(MumpsCoreServices& services) {
  mumps::generated::Mumps::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace mumps
