#include "vhdl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "vhdl/CoreServices.hpp"

namespace vhdl {

void install_lsp_module(VhdlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<VhdlServices,
                                VhdlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace vhdl
