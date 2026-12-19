// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "sexpression/CoreServices.hpp"

namespace sexpression {

struct SexpressionSharedServices : SexpressionSharedCoreServices,
                                   cursiv::SharedLspServices {};

struct SexpressionServices final
    : cursiv::LspServicesFor<SexpressionCoreServices,
                             SexpressionSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace sexpression
