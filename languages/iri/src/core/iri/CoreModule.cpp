// Installs the services of the iri language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "iri/CoreServices.hpp"
#include "iri/validation/IriValidator.hpp"
#include "iri/generated/Iri/Module.hpp"

namespace iri {

void install_core_module(IriCoreServices& services) {
  iri::generated::Iri::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace iri
