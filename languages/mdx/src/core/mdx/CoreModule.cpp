// Installs the services of the mdx language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "mdx/CoreServices.hpp"
#include "mdx/generated/Mdx/Module.hpp"
#include "mdx/validation/MdxValidator.hpp"

namespace mdx {

void install_core_module(MdxCoreServices& services) {
  mdx::generated::Mdx::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace mdx
