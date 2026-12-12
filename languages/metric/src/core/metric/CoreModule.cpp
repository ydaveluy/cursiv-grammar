// Installs the services of the metric language: first the parser and
// the other services generated from the grammar, then your own, such as the
// validation checks.

#include "metric/CoreServices.hpp"
#include "metric/validation/MetricValidator.hpp"
#include "metric/generated/Metric/Module.hpp"

namespace metric {

void install_core_module(MetricCoreServices& services) {
  metric::generated::Metric::installGeneratedModule(services);
  register_validation_checks(services);
}

}  // namespace metric
