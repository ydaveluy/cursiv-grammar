#include "glsl/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "glsl/CoreServices.hpp"

namespace glsl {

void install_lsp_module(GlslServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<GlslServices,
                                GlslSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace glsl
