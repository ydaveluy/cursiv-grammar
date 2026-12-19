// Installs the services of the recfile language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "recfile/CoreServices.hpp"
#include "recfile/generated/Recfile/Module.hpp"
#include "recfile/validation/RecfileValidator.hpp"

namespace recfile {

void install_core_module(RecfileCoreServices& services) {
  recfile::generated::Recfile::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace recfile
