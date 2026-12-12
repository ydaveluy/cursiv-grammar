// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "lucene/CoreServices.hpp"

namespace lucene {

struct LuceneSharedServices : LuceneSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct LuceneServices final
    : cursiv::LspServicesFor<LuceneCoreServices, LuceneSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace lucene
