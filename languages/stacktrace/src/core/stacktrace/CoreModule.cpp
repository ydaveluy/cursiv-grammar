// Installs the services of the stacktrace language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "stacktrace/CoreServices.hpp"
#include "stacktrace/generated/Stacktrace/Module.hpp"
#include "stacktrace/validation/StacktraceValidator.hpp"

namespace stacktrace {

void install_core_module(StacktraceCoreServices& services) {
  stacktrace::generated::Stacktrace::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace stacktrace
