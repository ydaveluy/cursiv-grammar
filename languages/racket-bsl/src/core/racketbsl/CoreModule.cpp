// Installs the services of the racketbsl language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "racketbsl/CoreServices.hpp"
#include "racketbsl/generated/RacketBsl/Module.hpp"
#include "racketbsl/validation/RacketBslValidator.hpp"

namespace racketbsl {

void install_core_module(RacketBslCoreServices& services) {
  racketbsl::generated::RacketBsl::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace racketbsl
