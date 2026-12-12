// Installs the services of the qif language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "qif/CoreServices.hpp"
#include "qif/validation/QifValidator.hpp"
#include "qif/generated/Qif/Module.hpp"

namespace qif {

void install_core_module(QifCoreServices& services) {
  qif::generated::Qif::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace qif
