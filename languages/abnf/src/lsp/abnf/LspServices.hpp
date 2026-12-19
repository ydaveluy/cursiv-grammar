// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "abnf/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace abnf {

struct AbnfSharedServices : AbnfSharedCoreServices,
                            cursiv::SharedLspServices {};

struct AbnfServices final
    : cursiv::LspServicesFor<AbnfCoreServices, AbnfSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace abnf
