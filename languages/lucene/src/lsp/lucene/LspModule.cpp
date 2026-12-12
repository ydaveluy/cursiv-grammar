#include "lucene/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "lucene/CoreServices.hpp"

namespace lucene {

void install_lsp_module(LuceneServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<LuceneServices,
                                LuceneSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace lucene
