#include "semver/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "semver/CoreServices.hpp"

namespace semver {

void install_lsp_module(SemverServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<SemverServices,
                                SemverSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace semver
