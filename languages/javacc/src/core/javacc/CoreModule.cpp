// Installs the services of the javacc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "javacc/CoreServices.hpp"
#include "cursiv/parser/Parser.hpp"
#include "javacc/UnicodeEscapes.hpp"
#include "javacc/validation/JavaccValidator.hpp"
#include "javacc/generated/Javacc/Module.hpp"

namespace javacc {

void install_core_module(JavaccCoreServices& services) {
  javacc::generated::Javacc::installGeneratedModule(services);
  services.parser = cursiv::translatingParser(std::move(services.parser),
                                               translate_unicode_escapes);
  register_validation_checks(services);
}

}  // namespace javacc
