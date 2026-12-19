// Installs the services of the css3 language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "css3/CoreServices.hpp"
#include "css3/generated/Css3/Module.hpp"
#include "css3/validation/Css3Validator.hpp"

namespace css3 {

void install_core_module(Css3CoreServices& services) {
  css3::generated::Css3::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace css3
