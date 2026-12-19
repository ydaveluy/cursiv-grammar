// Installs the services of the gml language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "gml/CoreServices.hpp"
#include "gml/generated/Gml/Module.hpp"
#include "gml/validation/GmlValidator.hpp"

namespace gml {

void install_core_module(GmlCoreServices& services) {
  gml::generated::Gml::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace gml
