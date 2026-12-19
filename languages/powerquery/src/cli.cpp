// The powerquery command line: it checks a file and prints its diagnostics
// (`--help` lists the options). It returns 0 without errors, 1 for document
// errors, 2 for invalid arguments or paths, 3 for an internal or output error.

#include "cursiv/cli.hpp"

#include "cursiv/services/CoreLanguage.hpp"
#include "powerquery/CoreServices.hpp"

// Adds the language to the workspace that the command line creates.
constexpr auto kRegister =
    &cursiv::registerLanguage<powerquery::PowerqueryCoreServices,
                              powerquery::PowerquerySharedCoreServices,
                              powerquery::install_core_module>;

int main(int argc, char** argv) {
  return cursiv::runCli<powerquery::PowerquerySharedCoreServices>(argc, argv,
                                                                  kRegister);
}
