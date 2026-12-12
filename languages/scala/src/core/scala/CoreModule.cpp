// Installs the services of the scala language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <utility>

#include "cursiv/parser/Parser.hpp"
#include "scala/CoreServices.hpp"
#include "scala/UnicodeSource.hpp"
#include "scala/validation/ScalaValidator.hpp"
#include "scala/generated/Scala/Module.hpp"

namespace scala {

void install_core_module(ScalaCoreServices& services) {
  scala::generated::Scala::installGeneratedModule(services);
  services.parser = cursiv::translatingParser(
      std::move(services.parser), translate_unicode_source);
  register_validation_checks(services);
}

}  // namespace scala
