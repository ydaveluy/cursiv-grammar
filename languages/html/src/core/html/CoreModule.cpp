// Installs the services of the html language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "html/CoreServices.hpp"
#include "html/generated/Html/Module.hpp"
#include "html/validation/HtmlValidator.hpp"

namespace html {

void install_core_module(HtmlCoreServices& services) {
  html::generated::Html::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace html
