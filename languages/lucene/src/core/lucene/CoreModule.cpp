// Installs the services of the lucene language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "lucene/CoreServices.hpp"
#include "lucene/generated/Lucene/Module.hpp"
#include "lucene/validation/LuceneValidator.hpp"

namespace lucene {

void install_core_module(LuceneCoreServices& services) {
  lucene::generated::Lucene::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace lucene
