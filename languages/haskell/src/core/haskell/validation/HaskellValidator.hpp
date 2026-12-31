#pragma once

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"
#include "haskell/ast.hpp"

namespace haskell {

class HaskellValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;
  void checkDo(const ast::DoExpr& node,
               cursiv::ValidationAcceptor& accept) const;
  void checkFixity(const ast::FixityDecl& node,
                   cursiv::ValidationAcceptor& accept) const;
  void checkRec(const ast::DoStmt& node,
                cursiv::ValidationAcceptor& accept) const;
};

struct HaskellCoreServices;
void register_validation_checks(HaskellCoreServices& services);

}  // namespace haskell
