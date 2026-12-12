#include "html/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "html/CoreServices.hpp"

namespace html {

void install_lsp_module(HtmlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<HtmlServices,
                                HtmlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace html
