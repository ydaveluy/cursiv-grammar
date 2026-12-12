#include "srt/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "srt/CoreServices.hpp"

namespace srt {

void install_lsp_module(SrtServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SrtServices,
                                SrtSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace srt
