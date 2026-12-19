// Installs the services of the scala language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "scala/CoreServices.hpp"
#include "scala/UnicodeSource.hpp"
#include "scala/generated/Scala/Module.hpp"
#include "scala/validation/ScalaValidator.hpp"

namespace scala {

void install_core_module(ScalaCoreServices& services) {
  scala::generated::Scala::installGeneratedModule(services);
  services.sourceTranslator = std::make_unique<UnicodeEscapeTranslator>();
  register_validation_checks(services);
}

}  // namespace scala
