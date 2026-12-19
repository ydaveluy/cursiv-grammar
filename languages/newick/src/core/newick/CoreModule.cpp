// Installs the services of the newick language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "newick/CoreServices.hpp"
#include "newick/generated/Newick/Module.hpp"
#include "newick/validation/NewickValidator.hpp"

namespace newick {

void install_core_module(NewickCoreServices& services) {
  newick::generated::Newick::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace newick
