// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "lambda/CoreServices.hpp"

namespace lambda {

struct LambdaSharedServices : LambdaSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LambdaServices final
    : cursiv::LspServicesFor<LambdaCoreServices, LambdaSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace lambda
