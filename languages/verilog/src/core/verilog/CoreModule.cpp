// Installs the services of the verilog language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "verilog/CoreServices.hpp"
#include "verilog/generated/Verilog/Module.hpp"
#include "verilog/validation/VerilogValidator.hpp"

namespace verilog {

void install_core_module(VerilogCoreServices& services) {
  verilog::generated::Verilog::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace verilog
