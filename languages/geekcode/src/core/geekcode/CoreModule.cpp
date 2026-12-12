// Installs the services of the geekcode language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "geekcode/CoreServices.hpp"
#include "geekcode/validation/GeekcodeValidator.hpp"
#include "geekcode/generated/Geekcode/Module.hpp"

namespace geekcode {

void install_core_module(GeekcodeCoreServices& services) {
  geekcode::generated::Geekcode::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace geekcode
