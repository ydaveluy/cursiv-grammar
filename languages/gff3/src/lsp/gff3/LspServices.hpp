// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "gff3/CoreServices.hpp"

namespace gff3 {

struct Gff3SharedServices : Gff3SharedCoreServices,
                                           cursiv::SharedLspServices {};

struct Gff3Services final
    : cursiv::LspServicesFor<Gff3CoreServices, Gff3SharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace gff3
