// Installs the services of the xsdregex language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "xsdregex/CoreServices.hpp"
#include "xsdregex/validation/XsdRegexValidator.hpp"
#include "xsdregex/generated/XsdRegex/Module.hpp"

namespace xsdregex {

void install_core_module(XsdRegexCoreServices& services) {
  xsdregex::generated::XsdRegex::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace xsdregex
