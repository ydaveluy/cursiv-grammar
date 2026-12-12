// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "fasta/CoreServices.hpp"

namespace fasta {

struct FastaSharedServices : FastaSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct FastaServices final
    : cursiv::LspServicesFor<FastaCoreServices, FastaSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace fasta
