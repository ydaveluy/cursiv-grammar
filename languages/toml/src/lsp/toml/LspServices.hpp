// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "toml/CoreServices.hpp"

namespace toml {

struct TomlSharedServices : TomlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct TomlServices final
    : cursiv::LspServicesFor<TomlCoreServices, TomlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace toml
