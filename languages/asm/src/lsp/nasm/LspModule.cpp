#include "nasm/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "nasm/CoreServices.hpp"

namespace nasm {

void install_lsp_module(NasmServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<NasmServices,
                                NasmSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace nasm
