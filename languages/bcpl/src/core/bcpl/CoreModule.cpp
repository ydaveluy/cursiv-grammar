// Installs the services of the bcpl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "bcpl/CoreServices.hpp"
#include "bcpl/SectionTags.hpp"
#include "bcpl/validation/BcplValidator.hpp"
#include "bcpl/generated/Bcpl/Module.hpp"
#include "cursiv/parser/Parser.hpp"

namespace bcpl {

void install_core_module(BcplCoreServices& services) {
  bcpl::generated::Bcpl::installGeneratedModule(services);
  services.parser = cursiv::translatingParser(std::move(services.parser),
                                               translate_section_tags);
  register_validation_checks(services);
}

}  // namespace bcpl
