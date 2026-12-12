// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "xsdregex/CoreServices.hpp"

namespace xsdregex {

struct XsdRegexSharedServices : XsdRegexSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct XsdRegexServices final
    : cursiv::LspServicesFor<XsdRegexCoreServices, XsdRegexSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace xsdregex
