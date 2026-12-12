#include "evmbytecode/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "evmbytecode/CoreServices.hpp"

namespace evmbytecode {

void install_lsp_module(EvmBytecodeServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<EvmBytecodeServices,
                                EvmBytecodeSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace evmbytecode
