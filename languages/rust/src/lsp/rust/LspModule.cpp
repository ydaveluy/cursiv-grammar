#include "rust/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "rust/CoreServices.hpp"

namespace rust {

void install_lsp_module(RustServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RustServices,
                                RustSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace rust
