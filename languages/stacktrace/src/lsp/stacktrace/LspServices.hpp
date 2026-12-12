// The services of the language server: the core services of the language plus
// the editor services. To add an editor service, declare it here.
#pragma once

#include "cursiv/services/LspServicesFor.hpp"
#include "cursiv/services/SharedLspServices.hpp"
#include "stacktrace/CoreServices.hpp"

namespace stacktrace {

struct StacktraceSharedServices : StacktraceSharedCoreServices,
                                           cursiv::SharedLspServices {};

struct StacktraceServices final
    : cursiv::LspServicesFor<StacktraceCoreServices, StacktraceSharedServices> {
  using LspServicesFor::LspServicesFor;
};

}  // namespace stacktrace
