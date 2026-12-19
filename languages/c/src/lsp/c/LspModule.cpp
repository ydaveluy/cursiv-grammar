#include "c/LspModule.hpp"

#include "c/CoreServices.hpp"
#include "cursiv/services/LspLanguage.hpp"

namespace c {

void install_lsp_module(CServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CServices, CSharedServices, install_core_module,
                              install_lsp_module>(sharedServices);
}

}  // namespace c
