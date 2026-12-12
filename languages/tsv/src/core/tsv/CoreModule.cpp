// Installs the services of the tsv language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "tsv/CoreServices.hpp"
#include "tsv/validation/TsvValidator.hpp"
#include "tsv/generated/Tsv/Module.hpp"

namespace tsv {

void install_core_module(TsvCoreServices& services) {
  tsv::generated::Tsv::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace tsv
