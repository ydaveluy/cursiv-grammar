// Installs the services of the java language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "java/CoreServices.hpp"
#include "java/UnicodeEscapeTranslator.hpp"
#include "java/generated/Java/Module.hpp"
#include "java/validation/JavaValidator.hpp"

namespace java {

void install_core_module(JavaCoreServices& services) {
  java::generated::Java::installGeneratedModule(services);
  services.sourceTranslator = std::make_unique<UnicodeEscapeTranslator>();
  register_validation_checks(services);
}

}  // namespace java
