// Installs the services of the gedcom language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "gedcom/CoreServices.hpp"
#include "gedcom/validation/GedcomValidator.hpp"
#include "gedcom/generated/Gedcom/Module.hpp"

namespace gedcom {

void install_core_module(GedcomCoreServices& services) {
  gedcom::generated::Gedcom::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace gedcom
