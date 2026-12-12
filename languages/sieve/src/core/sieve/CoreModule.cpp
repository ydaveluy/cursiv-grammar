// Installs the services of the sieve language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "sieve/CoreServices.hpp"
#include "sieve/validation/SieveValidator.hpp"
#include "sieve/generated/Sieve/Module.hpp"

namespace sieve {

void install_core_module(SieveCoreServices& services) {
  sieve::generated::Sieve::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace sieve
