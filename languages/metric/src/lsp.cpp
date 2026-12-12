// The metric language server. The editor starts it and talks to it
// over standard input and output.

#include "cursiv/runtime/LanguageServerMain.hpp"
#include "metric/LspModule.hpp"

int main(int argc, char** argv) {
  return cursiv::runLanguageServerMain<
      metric::MetricSharedServices>(
      argc, argv, "metric-lsp", &metric::register_lsp_services);
}
