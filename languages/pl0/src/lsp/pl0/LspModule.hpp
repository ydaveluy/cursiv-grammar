#pragma once

#include "cursiv/services/SharedCoreServices.hpp"
#include "pl0/LspServices.hpp"

namespace pl0 {

// Installs your own editor services, such as a formatter or a hover
// provider, over the defaults. Add yours in LspModule.cpp.
void install_lsp_module(Pl0Services& services);

// Adds this language to the workspace of the language server; `main` passes
// it to the server.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices);

}  // namespace pl0
