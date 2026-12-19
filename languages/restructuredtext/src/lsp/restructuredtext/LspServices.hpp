// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "restructuredtext/CoreServices.hpp"

namespace restructuredtext {

struct RestructuredtextSharedServices : RestructuredtextSharedCoreServices,
                                        cursiv::SharedLspServices {};

struct RestructuredtextServices final
    : cursiv::LspServicesFor<RestructuredtextCoreServices,
                             RestructuredtextSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace restructuredtext
