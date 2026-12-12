// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "bibcode/CoreServices.hpp"

namespace bibcode {

struct BibcodeSharedServices : BibcodeSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct BibcodeServices final
    : cursiv::LspServicesFor<BibcodeCoreServices, BibcodeSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace bibcode
