// Checks on parameter lists shared by functions, lambdas and constructors.
#pragma once

#include "cursiv/services/DefaultCoreService.hpp"
#include "cursiv/validation/ValidationAcceptor.hpp"
#include "squirrel/ast.hpp"

namespace squirrel {

class SquirrelValidator final : public cursiv::DefaultCoreService {
 public:
  using cursiv::DefaultCoreService::DefaultCoreService;
  void checkFunction(const ast::FunctionDecl&,
                     cursiv::ValidationAcceptor&) const;
  void checkFunctionExpr(const ast::FunctionExpr&,
                         cursiv::ValidationAcceptor&) const;
  void checkLambda(const ast::LambdaExpr&, cursiv::ValidationAcceptor&) const;
  void checkConstructor(const ast::ConstructorDecl&,
                        cursiv::ValidationAcceptor&) const;
  void checkRawCall(const ast::RawCallExpr&, cursiv::ValidationAcceptor&) const;
  void checkClassTarget(const ast::ClassDecl&,
                        cursiv::ValidationAcceptor&) const;
  void checkMemberName(const ast::ClassMember&,
                       cursiv::ValidationAcceptor&) const;
  void checkTableNames(const ast::TableExpr&,
                       cursiv::ValidationAcceptor&) const;
  void checkLocalFunctionName(const ast::LocalFunctionDecl&,
                              cursiv::ValidationAcceptor&) const;
};

struct SquirrelCoreServices;
void register_validation_checks(SquirrelCoreServices& services);

}  // namespace squirrel
