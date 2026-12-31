// Installs the services of the bibcode language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "bibcode/CoreServices.hpp"
#include "bibcode/generated/Bibcode/Module.hpp"
#include "bibcode/validation/BibcodeValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace bibcode {

void install_core_module(BibcodeCoreServices& services) {
  bibcode::generated::Bibcode::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace bibcode
