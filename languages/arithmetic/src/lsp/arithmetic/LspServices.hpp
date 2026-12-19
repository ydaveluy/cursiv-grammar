// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "arithmetic/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace arithmetic {

struct ArithmeticSharedServices : ArithmeticSharedCoreServices,
                                  cursiv::SharedLspServices {};

struct ArithmeticServices final
    : cursiv::LspServicesFor<ArithmeticCoreServices, ArithmeticSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace arithmetic
