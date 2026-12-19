// Installs the services of the bibcode language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "bibcode/CoreServices.hpp"
#include "bibcode/generated/Bibcode/Module.hpp"
#include "bibcode/validation/BibcodeValidator.hpp"

namespace bibcode {

void install_core_module(BibcodeCoreServices& services) {
  bibcode::generated::Bibcode::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace bibcode
