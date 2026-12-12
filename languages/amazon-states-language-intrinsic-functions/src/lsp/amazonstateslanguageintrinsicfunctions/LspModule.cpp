#include "amazonstateslanguageintrinsicfunctions/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "amazonstateslanguageintrinsicfunctions/CoreServices.hpp"

namespace amazonstateslanguageintrinsicfunctions {

void install_lsp_module(AmazonStatesLanguageIntrinsicFunctionsServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AmazonStatesLanguageIntrinsicFunctionsServices,
                                AmazonStatesLanguageIntrinsicFunctionsSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace amazonstateslanguageintrinsicfunctions
