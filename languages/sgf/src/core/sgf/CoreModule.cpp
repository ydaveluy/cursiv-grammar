// Installs the services of the sgf language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "sgf/CoreServices.hpp"
#include "sgf/validation/SgfValidator.hpp"
#include "sgf/generated/Sgf/Module.hpp"

namespace sgf {

void install_core_module(SgfCoreServices& services) {
  sgf::generated::Sgf::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace sgf
