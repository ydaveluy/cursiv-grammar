// Installs the services of the ply language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "ply/CoreServices.hpp"
#include "ply/validation/PlyValidator.hpp"
#include "ply/generated/Ply/Module.hpp"

namespace ply {

void install_core_module(PlyCoreServices& services) {
  ply::generated::Ply::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace ply
