#include "restructuredtext/LspModule.hpp"

#include <memory>

#include "cursiv/navigation/RenameProvider.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "restructuredtext/CoreServices.hpp"
#include "restructuredtext/RestructuredtextCompletionProvider.hpp"

namespace restructuredtext {

void install_lsp_module(RestructuredtextServices& services) {
  services.completionProvider =
      std::make_unique<RestructuredtextCompletionProvider>(services);
  // Uses in directive and footnote bodies are plain text: a rename would miss
  // them.
  services.renameProvider = nullptr;
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<RestructuredtextServices,
                              RestructuredtextSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace restructuredtext
