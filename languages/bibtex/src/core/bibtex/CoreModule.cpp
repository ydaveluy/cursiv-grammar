// Installs the services of the bibtex language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "bibtex/CoreServices.hpp"
#include "bibtex/validation/BibtexValidator.hpp"
#include "bibtex/generated/Bibtex/Module.hpp"

namespace bibtex {

void install_core_module(BibtexCoreServices& services) {
  bibtex::generated::Bibtex::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace bibtex
