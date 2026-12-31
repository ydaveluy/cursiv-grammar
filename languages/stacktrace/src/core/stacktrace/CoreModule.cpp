// Installs the services of the stacktrace language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "stacktrace/CoreServices.hpp"
#include "stacktrace/generated/Stacktrace/Module.hpp"
#include "stacktrace/validation/StacktraceValidator.hpp"

namespace stacktrace {

void install_core_module(StacktraceCoreServices& services) {
  stacktrace::generated::Stacktrace::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace stacktrace
