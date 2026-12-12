#include "bibtex/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "bibtex/CoreServices.hpp"

namespace bibtex {

void install_lsp_module(BibtexServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BibtexServices,
                                BibtexSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace bibtex
