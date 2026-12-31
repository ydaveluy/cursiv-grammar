// Installs the services of the python language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "python/CoreServices.hpp"
#include "python/generated/Python/Module.hpp"
#include "python/validation/PythonValidator.hpp"

namespace python {

void install_core_module(PythonCoreServices& services) {
  python::generated::Python::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace python
