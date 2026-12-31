#include "protobuf/LspModule.hpp"

#include <memory>

#include "cursiv/services/LspLanguage.hpp"
#include "protobuf/CoreServices.hpp"
#include "protobuf/ProtobufRenameProvider.hpp"

namespace protobuf {

void install_lsp_module(ProtobufServices& services) {
  services.renameProvider = std::make_unique<ProtobufRenameProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ProtobufServices, ProtobufSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace protobuf
