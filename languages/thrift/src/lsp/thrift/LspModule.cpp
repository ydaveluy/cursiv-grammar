#include "thrift/LspModule.hpp"

#include <memory>

#include "cursiv/services/LspLanguage.hpp"
#include "thrift/CoreServices.hpp"
#include "thrift/ThriftRenameProvider.hpp"

namespace thrift {

void install_lsp_module(ThriftServices& services) {
  services.renameProvider = std::make_unique<ThriftRenameProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ThriftServices, ThriftSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace thrift
