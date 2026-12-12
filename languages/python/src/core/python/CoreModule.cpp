// Installs the services of the python language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "python/CoreServices.hpp"
#include "python/validation/PythonValidator.hpp"
#include "python/generated/Python/Module.hpp"

namespace python {

void install_core_module(PythonCoreServices& services) {
  python::generated::Python::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace python
