#pragma once

#include "cursiv/services/SharedCoreServices.hpp"
#include "toml/LspServices.hpp"

namespace toml {

// Installs your own editor services, such as a formatter or a hover
// provider, over the defaults. Add yours in LspModule.cpp.
void install_lsp_module(TomlServices& services);

// Adds this language to the workspace of the language server; `main` passes
// it to the server.
void register_lsp_services(cursiv::SharedCoreServices& sharedServices);

}  // namespace toml
