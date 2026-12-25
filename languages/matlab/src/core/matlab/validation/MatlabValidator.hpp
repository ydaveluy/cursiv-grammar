// The checks of this language: what the grammar accepts but the language
// does not.
#pragma once

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"
#include "matlab/ast.hpp"

namespace matlab {

class MatlabValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;

  void checkEnd(const ast::EndExpr& end,
                cursiv::ValidationAcceptor& accept) const;
  void checkIgnoredOutput(const ast::IgnoredOutput& output,
                          cursiv::ValidationAcceptor& accept) const;
};

struct MatlabCoreServices;
void register_validation_checks(MatlabCoreServices& services);

}  // namespace matlab
