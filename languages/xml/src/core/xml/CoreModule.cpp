// Installs the services of the xml language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "xml/CoreServices.hpp"
#include "xml/validation/XmlValidator.hpp"
#include "xml/generated/Xml/Module.hpp"

namespace xml {

void install_core_module(XmlCoreServices& services) {
  xml::generated::Xml::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace xml
