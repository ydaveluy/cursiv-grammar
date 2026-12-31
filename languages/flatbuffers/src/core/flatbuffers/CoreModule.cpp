// Installs the services of the flatbuffers language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "flatbuffers/CoreServices.hpp"
#include "flatbuffers/generated/Flatbuffers/Module.hpp"
#include "flatbuffers/references/FlatbuffersScopeComputation.hpp"
#include "flatbuffers/references/FlatbuffersScopeProvider.hpp"
#include "flatbuffers/validation/FlatbuffersDocumentValidator.hpp"
#include "flatbuffers/validation/FlatbuffersValidator.hpp"

namespace flatbuffers {

void install_core_module(FlatbuffersCoreServices& services) {
  flatbuffers::generated::Flatbuffers::installGeneratedModule(services);
  services.includes = std::make_unique<FlatbuffersIncludes>(services);
  services.scopeComputation =
      std::make_unique<FlatbuffersScopeComputation>(services);
  services.scopeProvider = std::make_unique<FlatbuffersScopeProvider>(services);
  services.documentValidator =
      std::make_unique<FlatbuffersDocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace flatbuffers
