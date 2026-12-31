// Installs the services of the fasta language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "fasta/CoreServices.hpp"
#include "fasta/generated/Fasta/Module.hpp"
#include "fasta/validation/FastaValidator.hpp"

namespace fasta {

void install_core_module(FastaCoreServices& services) {
  fasta::generated::Fasta::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace fasta
