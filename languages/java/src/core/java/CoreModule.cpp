// Installs the services of the java language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "cursiv/parser/Parser.hpp"
#include "java/CoreServices.hpp"
#include "java/UnicodeEscapes.hpp"
#include "java/validation/JavaValidator.hpp"
#include "java/generated/Java/Module.hpp"

namespace java {

void install_core_module(JavaCoreServices& services) {
  java::generated::Java::installGeneratedModule(services);
  services.parser = cursiv::translatingParser(std::move(services.parser),
                                               translate_unicode_escapes);
  register_validation_checks(services);
}

}  // namespace java
