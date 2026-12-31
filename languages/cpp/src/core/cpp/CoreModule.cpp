// Installs the services of the cpp language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cpp/CoreServices.hpp"
#include "cpp/generated/Cpp/Module.hpp"
#include "cpp/validation/CppValidator.hpp"
#include "cursiv/references/EmptyScopeComputation.hpp"

namespace cpp {

void install_core_module(CppCoreServices& services) {
  cpp::generated::Cpp::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace cpp
