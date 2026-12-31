// Installs the services of the metric language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include <memory>

#include "cursiv/references/EmptyScopeComputation.hpp"
#include "metric/CoreServices.hpp"
#include "metric/generated/Metric/Module.hpp"
#include "metric/validation/MetricValidator.hpp"

namespace metric {

void install_core_module(MetricCoreServices& services) {
  metric::generated::Metric::installGeneratedModule(services);
  // Without references, the language needs no local symbols.
  services.scopeComputation =
      std::make_unique<cursiv::EmptyScopeComputation>(services);
  register_validation_checks(services);
}

}  // namespace metric
