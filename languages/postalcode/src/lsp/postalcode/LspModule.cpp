#include "postalcode/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "postalcode/CoreServices.hpp"

namespace postalcode {

void install_lsp_module(PostalcodeServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<PostalcodeServices,
                                PostalcodeSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace postalcode
