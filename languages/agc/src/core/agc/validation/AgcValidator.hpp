// The checks of this language. None yet: nothing here needs a check beyond
// parsing.
#pragma once

#include "agc/ast.hpp"
#include "cursiv/services/DefaultCoreService.hpp"

namespace agc {

class AgcValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;
};

struct AgcCoreServices;
void register_validation_checks(AgcCoreServices& services);

}  // namespace agc
