#include "xpath/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "xpath/CoreServices.hpp"

namespace xpath {

void install_lsp_module(XpathServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<XpathServices,
                                XpathSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace xpath
