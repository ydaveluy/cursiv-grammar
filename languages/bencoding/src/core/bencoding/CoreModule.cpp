// Installs the services of the bencoding language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "bencoding/CoreServices.hpp"
#include "bencoding/generated/Bencoding/Module.hpp"
#include "bencoding/validation/BencodingValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace bencoding {

void install_core_module(BencodingCoreServices& services) {
  bencoding::generated::Bencoding::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace bencoding
