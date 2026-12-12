#include "upnp/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "upnp/CoreServices.hpp"

namespace upnp {

void install_lsp_module(UpnpServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<UpnpServices,
                                UpnpSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace upnp
