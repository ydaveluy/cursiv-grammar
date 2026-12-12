#include "quakemap/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "quakemap/CoreServices.hpp"

namespace quakemap {

void install_lsp_module(QuakemapServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<QuakemapServices,
                                QuakemapSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace quakemap
