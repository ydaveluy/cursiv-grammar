// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "sqlite/CoreServices.hpp"

namespace sqlite {

struct SqliteSharedServices : SqliteSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct SqliteServices final
    : cursiv::LspServicesFor<SqliteCoreServices, SqliteSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace sqlite
