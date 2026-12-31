// Installs the services of the graphstreamdgs language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "graphstreamdgs/CoreServices.hpp"
#include "graphstreamdgs/generated/GraphstreamDgs/Module.hpp"
#include "graphstreamdgs/references/GraphstreamDgsScopeProvider.hpp"
#include "graphstreamdgs/validation/GraphstreamDgsDocumentValidator.hpp"
#include "graphstreamdgs/validation/GraphstreamDgsValidator.hpp"

namespace graphstreamdgs {

void install_core_module(GraphstreamDgsCoreServices& services) {
  graphstreamdgs::generated::GraphstreamDgs::installGeneratedModule(services);
  services.scopeProvider =
      std::make_unique<GraphstreamDgsScopeProvider>(services);
  services.documentValidator =
      std::make_unique<GraphstreamDgsDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace graphstreamdgs
