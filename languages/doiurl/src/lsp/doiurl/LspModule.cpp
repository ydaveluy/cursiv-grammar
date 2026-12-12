#include "doiurl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "doiurl/CoreServices.hpp"

namespace doiurl {

void install_lsp_module(DoiurlServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<DoiurlServices,
                                DoiurlSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace doiurl
