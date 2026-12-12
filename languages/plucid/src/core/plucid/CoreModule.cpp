// Installs the services of the plucid language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "plucid/CoreServices.hpp"
#include "plucid/validation/PlucidValidator.hpp"
#include "plucid/generated/Plucid/Module.hpp"

namespace plucid {

void install_core_module(PlucidCoreServices& services) {
  plucid::generated::Plucid::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace plucid
