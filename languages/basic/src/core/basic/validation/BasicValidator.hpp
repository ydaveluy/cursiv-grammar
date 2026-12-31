// The checks of this language: none yet. Line numbers may repeat, so nothing in
// this AST needs a check beyond parsing and linking.
#pragma once

#include "basic/ast.hpp"
#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"

namespace basic {

class BasicValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;
};

struct BasicCoreServices;
void register_validation_checks(BasicCoreServices& services);

}  // namespace basic
