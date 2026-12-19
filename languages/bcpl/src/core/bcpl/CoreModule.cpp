// Installs the services of the bcpl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "bcpl/CoreServices.hpp"
#include "bcpl/SectionTagTranslator.hpp"
#include "bcpl/generated/Bcpl/Module.hpp"
#include "bcpl/validation/BcplValidator.hpp"

namespace bcpl {

void install_core_module(BcplCoreServices& services) {
  bcpl::generated::Bcpl::installGeneratedModule(services);
  services.sourceTranslator = std::make_unique<SectionTagTranslator>();
  register_validation_checks(services);
}

}  // namespace bcpl
