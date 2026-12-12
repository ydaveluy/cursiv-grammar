#include "xml/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "xml/CoreServices.hpp"

namespace xml {

void install_lsp_module(XmlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<XmlServices,
                                XmlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace xml
