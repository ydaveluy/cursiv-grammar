#include "php/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "php/CoreServices.hpp"

namespace php {

void install_lsp_module(PhpServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PhpServices,
                                PhpSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace php
