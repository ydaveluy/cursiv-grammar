// Installs the services of the modelica language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "modelica/CoreServices.hpp"
#include "modelica/generated/Modelica/Module.hpp"
#include "modelica/validation/ModelicaValidator.hpp"

namespace modelica {

void install_core_module(ModelicaCoreServices& services) {
  modelica::generated::Modelica::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace modelica
