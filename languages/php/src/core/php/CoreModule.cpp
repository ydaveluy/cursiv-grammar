// Installs the services of the php language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "php/CoreServices.hpp"
#include "php/generated/Php/Module.hpp"
#include "php/validation/PhpValidator.hpp"

namespace php {

void install_core_module(PhpCoreServices& services) {
  php::generated::Php::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace php
