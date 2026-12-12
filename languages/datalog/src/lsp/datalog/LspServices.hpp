// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "datalog/CoreServices.hpp"

namespace datalog {

struct DatalogSharedServices : DatalogSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct DatalogServices final
    : cursiv::LspServicesFor<DatalogCoreServices, DatalogSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace datalog
