// Installs the services of the gff3 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "gff3/CoreServices.hpp"
#include "gff3/generated/Gff3/Module.hpp"
#include "gff3/references/Gff3References.hpp"
#include "gff3/references/Gff3ScopeComputation.hpp"
#include "gff3/validation/Gff3DocumentValidator.hpp"
#include "gff3/validation/Gff3Validator.hpp"

namespace gff3 {

void install_core_module(Gff3CoreServices& services) {
  gff3::generated::Gff3::installGeneratedModule(services);
  services.references = std::make_unique<Gff3References>(services);
  services.scopeComputation = std::make_unique<Gff3ScopeComputation>(services);
  services.documentValidator =
      std::make_unique<Gff3DocumentValidator>(services);
  register_validation_checks(services);
}

}  // namespace gff3
