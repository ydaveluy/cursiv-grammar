// Installs the services of the sqlite language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "sqlite/CoreServices.hpp"
#include "sqlite/validation/SqliteValidator.hpp"
#include "sqlite/generated/Sqlite/Module.hpp"

namespace sqlite {

void install_core_module(SqliteCoreServices& services) {
  sqlite::generated::Sqlite::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace sqlite
