#include "capnproto/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "capnproto/CoreServices.hpp"

namespace capnproto {

void install_lsp_module(CapnprotoServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<CapnprotoServices,
                                CapnprotoSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace capnproto
