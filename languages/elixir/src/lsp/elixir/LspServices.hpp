// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "elixir/CoreServices.hpp"

namespace elixir {

struct ElixirSharedServices : ElixirSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct ElixirServices final
    : cursiv::LspServicesFor<ElixirCoreServices, ElixirSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace elixir
