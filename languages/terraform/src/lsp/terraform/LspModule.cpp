#include "terraform/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "terraform/CoreServices.hpp"

namespace terraform {

void install_lsp_module(TerraformServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<TerraformServices,
                                TerraformSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace terraform
