// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "postalcode/CoreServices.hpp"

namespace postalcode {

struct PostalcodeSharedServices : PostalcodeSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct PostalcodeServices final
    : cursiv::LspServicesFor<PostalcodeCoreServices, PostalcodeSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace postalcode
