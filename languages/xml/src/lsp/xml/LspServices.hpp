// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "xml/CoreServices.hpp"

namespace xml {

struct XmlSharedServices : XmlSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct XmlServices final
    : cursiv::LspServicesFor<XmlCoreServices, XmlSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace xml
