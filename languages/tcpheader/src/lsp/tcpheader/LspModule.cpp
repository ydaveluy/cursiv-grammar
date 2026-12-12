#include "tcpheader/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "tcpheader/CoreServices.hpp"

namespace tcpheader {

void install_lsp_module(TcpheaderServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TcpheaderServices,
                                TcpheaderSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace tcpheader
