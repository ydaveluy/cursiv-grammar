// Installs the services of the pgn language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "pgn/CoreServices.hpp"
#include "pgn/validation/PgnValidator.hpp"
#include "pgn/generated/Pgn/Module.hpp"

namespace pgn {

void install_core_module(PgnCoreServices& services) {
  pgn::generated::Pgn::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace pgn
