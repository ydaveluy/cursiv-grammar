#include "amazonstateslanguage/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "amazonstateslanguage/CoreServices.hpp"

namespace amazonstateslanguage {

void install_lsp_module(AmazonStatesLanguageServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AmazonStatesLanguageServices,
                                AmazonStatesLanguageSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace amazonstateslanguage
