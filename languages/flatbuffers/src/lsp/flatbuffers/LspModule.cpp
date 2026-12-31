#include "flatbuffers/LspModule.hpp"

#include <memory>

#include "cursiv/services/LspLanguage.hpp"
#include "flatbuffers/CoreServices.hpp"
#include "flatbuffers/FlatbuffersRenameProvider.hpp"

namespace flatbuffers {

void install_lsp_module(FlatbuffersServices& services) {
  services.renameProvider =
      std::make_unique<FlatbuffersRenameProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<FlatbuffersServices, FlatbuffersSharedServices,
                              install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace flatbuffers
