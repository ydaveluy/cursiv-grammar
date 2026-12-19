// Installs the services of the graphstreamdgs language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "graphstreamdgs/CoreServices.hpp"
#include "graphstreamdgs/generated/GraphstreamDgs/Module.hpp"
#include "graphstreamdgs/validation/GraphstreamDgsValidator.hpp"

namespace graphstreamdgs {

void install_core_module(GraphstreamDgsCoreServices& services) {
  graphstreamdgs::generated::GraphstreamDgs::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace graphstreamdgs
