#pragma once

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"
#include "golang/ast.hpp"

namespace golang {

class GolangValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;
  void checkSignature(const ast::Signature&, cursiv::ValidationAcceptor&) const;
};

struct GolangCoreServices;
void register_validation_checks(GolangCoreServices& services);

}  // namespace golang
