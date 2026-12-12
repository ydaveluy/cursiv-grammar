// Installs the services of the verilog language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "verilog/CoreServices.hpp"
#include "verilog/validation/VerilogValidator.hpp"
#include "verilog/generated/Verilog/Module.hpp"

namespace verilog {

void install_core_module(VerilogCoreServices& services) {
  verilog::generated::Verilog::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace verilog
