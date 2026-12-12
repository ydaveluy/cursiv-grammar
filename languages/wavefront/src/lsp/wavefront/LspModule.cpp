#include "wavefront/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "wavefront/CoreServices.hpp"

namespace wavefront {

void install_lsp_module(WavefrontServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<WavefrontServices,
                                WavefrontSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace wavefront
