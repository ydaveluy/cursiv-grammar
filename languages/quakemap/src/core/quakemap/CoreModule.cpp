// Installs the services of the quakemap language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "quakemap/CoreServices.hpp"
#include "quakemap/validation/QuakemapValidator.hpp"
#include "quakemap/generated/Quakemap/Module.hpp"

namespace quakemap {

void install_core_module(QuakemapCoreServices& services) {
  quakemap::generated::Quakemap::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace quakemap
