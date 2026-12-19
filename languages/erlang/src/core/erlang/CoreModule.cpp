// Installs the services of the erlang language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "erlang/CoreServices.hpp"
#include "erlang/generated/Erlang/Module.hpp"
#include "erlang/validation/ErlangValidator.hpp"

namespace erlang {

void install_core_module(ErlangCoreServices& services) {
  erlang::generated::Erlang::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace erlang
