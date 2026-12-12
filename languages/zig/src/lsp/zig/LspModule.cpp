#include "zig/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "zig/CoreServices.hpp"

namespace zig {

void install_lsp_module(ZigServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<ZigServices,
                                ZigSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace zig
