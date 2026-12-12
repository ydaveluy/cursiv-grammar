// The lua language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "lua/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      lua::LuaSharedServices>(
      argc, argv, "lua-lsp", &lua::register_lsp_services);
}
