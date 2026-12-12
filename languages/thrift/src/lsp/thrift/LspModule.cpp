#include "thrift/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "thrift/CoreServices.hpp"

namespace thrift {

void install_lsp_module(ThriftServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ThriftServices,
                                ThriftSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace thrift
