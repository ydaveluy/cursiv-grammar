#include "bibcode/LspModule.hpp"

#include "bibcode/CoreServices.hpp"
#include "cursiv/services/LspLanguage.hpp"

namespace bibcode {

void install_lsp_module(BibcodeServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<BibcodeServices, BibcodeSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace bibcode
