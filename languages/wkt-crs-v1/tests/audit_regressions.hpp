#pragma once
#include <string>

#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "wktcrsv1/ast.hpp"
#include "wktcrsv1/generated/WktCrsV1/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = wktcrsv1::generated::WktCrsV1::createParser();

  namespace ast = wktcrsv1::ast;
  cursiv::test::expectCleanParse(
      *parser,
      "TEST=LOCAL_CS[\"local\",LOCAL_DATUM[\"datum\",0],UNIT[\"metre\",1],AXIS["
      "\"x\",EAST]]\nOTHER=LOCAL_CS[\"local\",LOCAL_DATUM[\"datum\",0],UNIT["
      "\"metre\",1],AXIS[\"x\",EAST],AUTHORITY[\"CUSTOM\",\"abc\"]]\n");
}
}  // namespace audit_regressions
