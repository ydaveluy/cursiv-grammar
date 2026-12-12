#include "fasta/LspModule.hpp"

#include "cursiv/services/LspLanguage.hpp"
#include "fasta/CoreServices.hpp"

namespace fasta {

void install_lsp_module(FastaServices& /*services*/) {}

// Creates the services of this language for the language server: the
// defaults, then the core module, then the LSP module.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices) {
  cursiv::registerLspLanguage<FastaServices,
                                FastaSharedServices,
                                install_core_module, install_lsp_module>(
      sharedServices);
}

}  // namespace fasta
