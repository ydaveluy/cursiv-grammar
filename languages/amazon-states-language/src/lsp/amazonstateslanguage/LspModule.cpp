#include "amazonstateslanguage/LspModule.hpp"

#include <memory>

#include "amazonstateslanguage/AmazonStatesLanguageCompletionProvider.hpp"
#include "amazonstateslanguage/AmazonStatesLanguageRenameProvider.hpp"
#include "amazonstateslanguage/CoreServices.hpp"
#include "cursiv/services/LspLanguage.hpp"

namespace amazonstateslanguage {

void install_lsp_module(AmazonStatesLanguageServices& services) {
  services.completionProvider =
      std::make_unique<AmazonStatesLanguageCompletionProvider>(services);
  services.renameProvider =
      std::make_unique<AmazonStatesLanguageRenameProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<AmazonStatesLanguageServices,
                              AmazonStatesLanguageSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace amazonstateslanguage
