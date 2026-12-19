// Installs the services of the javacc language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "javacc/CoreServices.hpp"
#include "javacc/UnicodeEscapeTranslator.hpp"
#include "javacc/generated/Javacc/Module.hpp"
#include "javacc/validation/JavaccValidator.hpp"

namespace javacc {

void install_core_module(JavaccCoreServices& services) {
  javacc::generated::Javacc::installGeneratedModule(services);
  services.sourceTranslator = std::make_unique<UnicodeEscapeTranslator>();
  register_validation_checks(services);
}

}  // namespace javacc
