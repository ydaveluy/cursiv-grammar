// Installs the services of the fasta language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "fasta/CoreServices.hpp"
#include "fasta/generated/Fasta/Module.hpp"
#include "fasta/validation/FastaValidator.hpp"

namespace fasta {

void install_core_module(FastaCoreServices& services) {
  fasta::generated::Fasta::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace fasta
