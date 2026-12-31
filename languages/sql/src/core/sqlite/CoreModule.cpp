// Installs the services of the sqlite language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "sqlite/CoreServices.hpp"
#include "sqlite/generated/Sqlite/Module.hpp"
#include "sqlite/validation/SqliteValidator.hpp"

namespace sqlite {

void install_core_module(SqliteCoreServices& services) {
  sqlite::generated::Sqlite::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace sqlite
