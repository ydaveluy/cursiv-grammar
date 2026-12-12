#include "solidity/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "solidity/CoreServices.hpp"

namespace solidity {

void install_lsp_module(SolidityServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SolidityServices,
                                SoliditySharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace solidity
