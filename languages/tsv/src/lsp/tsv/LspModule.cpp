#include "tsv/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "tsv/CoreServices.hpp"

namespace tsv {

void install_lsp_module(TsvServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TsvServices,
                                TsvSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace tsv
