// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "geekcode/CoreServices.hpp"

namespace geekcode {

struct GeekcodeSharedServices : GeekcodeSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct GeekcodeServices final
    : cursiv::LspServicesFor<GeekcodeCoreServices, GeekcodeSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace geekcode
