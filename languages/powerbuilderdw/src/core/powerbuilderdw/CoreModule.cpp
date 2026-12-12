// Installs the services of the powerbuilderdw language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "powerbuilderdw/CoreServices.hpp"
#include "powerbuilderdw/validation/PowerbuilderdwValidator.hpp"
#include "powerbuilderdw/generated/Powerbuilderdw/Module.hpp"

namespace powerbuilderdw {

void install_core_module(PowerbuilderdwCoreServices& services) {
  powerbuilderdw::generated::Powerbuilderdw::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace powerbuilderdw
