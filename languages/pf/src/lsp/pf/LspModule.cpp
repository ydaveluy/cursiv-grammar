#include "pf/LspModule.hpp"

#include <memory>

#include "cursiv/services/LspLanguage.hpp"
#include "pf/CoreServices.hpp"
#include "pf/PfRenameProvider.hpp"

namespace pf {

void install_lsp_module(PfServices& services) {
  services.renameProvider = std::make_unique<PfRenameProvider>(services);
}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PfServices, PfSharedServices, install_core_module,
                              install_lsp_module>(sharedServices);
}

}  // namespace pf
