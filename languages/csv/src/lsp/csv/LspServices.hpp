// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "csv/CoreServices.hpp"
#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"

namespace csv {

struct CsvSharedServices : CsvSharedCoreServices, cursiv::SharedLspServices {};

struct CsvServices final
    : cursiv::LspServicesFor<CsvCoreServices, CsvSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace csv
