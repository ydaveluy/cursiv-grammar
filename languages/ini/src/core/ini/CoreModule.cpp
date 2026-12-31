// Installs the services of the ini language: first the parser and
// the other services generated from the grammar, then its reader.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "ini/CoreServices.hpp"
#include "ini/generated/INI/Module.hpp"

namespace ini {

void install_core_module(IniCoreServices& services) {
  ini::generated::INI::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  install_reader(services);
}

}  // namespace ini
