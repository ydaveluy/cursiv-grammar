// The services of the sqlite language.
#pragma once

#include <memory>

#include "cursiv/services/CoreServicesFor.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "sqlite/validation/SqliteValidator.hpp"

// The shared services belong to the whole workspace, such as its documents.
// The core services belong to this language. To add a service, declare it in
// the core services and create it in `install_core_module`.

namespace sqlite {

struct SqliteSharedCoreServices : virtual cursiv::SharedCoreServices {};

struct SqliteCoreServices : cursiv::CoreServicesFor<SqliteSharedCoreServices> {
  std::unique_ptr<const SqliteValidator> validator;

  using CoreServicesFor::CoreServicesFor;
};

// Installs the services of this language; see CoreModule.cpp.
void install_core_module(SqliteCoreServices& services);

}  // namespace sqlite
