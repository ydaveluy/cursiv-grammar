// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "calculator/CoreServices.hpp"

namespace calculator {

struct CalculatorSharedServices : CalculatorSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct CalculatorServices final
    : cursiv::LspServicesFor<CalculatorCoreServices, CalculatorSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace calculator
