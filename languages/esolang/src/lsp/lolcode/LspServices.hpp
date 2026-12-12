// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "lolcode/CoreServices.hpp"

namespace lolcode {

struct LolcodeSharedServices : LolcodeSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LolcodeServices final
    : cursiv::LspServicesFor<LolcodeCoreServices, LolcodeSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace lolcode
