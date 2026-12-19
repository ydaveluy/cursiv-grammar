// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "stringtemplate/CoreServices.hpp"

namespace stringtemplate {

struct StringtemplateSharedServices : StringtemplateSharedCoreServices,
                                      cursiv::SharedLspServices {};

struct StringtemplateServices final
    : cursiv::LspServicesFor<StringtemplateCoreServices,
                             StringtemplateSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace stringtemplate
