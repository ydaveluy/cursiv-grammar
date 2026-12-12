#include "xquery/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "xquery/CoreServices.hpp"

namespace xquery {

void install_lsp_module(XQueryServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<XQueryServices,
                                XQuerySharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace xquery
