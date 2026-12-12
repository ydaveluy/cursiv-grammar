#include "memcachedprotocol/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "memcachedprotocol/CoreServices.hpp"

namespace memcachedprotocol {

void install_lsp_module(MemcachedProtocolServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<MemcachedProtocolServices,
                                MemcachedProtocolSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace memcachedprotocol
