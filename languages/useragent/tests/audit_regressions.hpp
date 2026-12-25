#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "useragent/ast.hpp"
#include "useragent/generated/Useragent/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = useragent::generated::Useragent::createParser();

  namespace ast = useragent::ast;
  cursiv::test::expectCleanParse(*parser, "MyClient my-client/1.0-beta");

  for (const char* source : {R"(Client/1 (escaped \( and \) delimiters))",
                             R"(Client (outer (inner) escaped \) end))"}) {
    const auto comment_result =
        cursiv::test::expectCleanParse(*parser, source, source);
    const auto* document = comment_result.valueAs<ast::Document>();
    CHECK(document && document->products.size() == 1 &&
          document->products[0]->comments.size() == 1);
  }
  {
    const auto multiple = cursiv::test::expectCleanParse(
        *parser, "Client/1 (first) (second) Other/2 (third)\n");
    const auto* document = multiple.valueAs<ast::Document>();
    CHECK(document && document->products.size() == 2 &&
          document->products[0]->comments.size() == 2 &&
          document->products[0]->comments[0] == "first" &&
          document->products[0]->comments[1] == "second" &&
          document->products[1]->comments.size() == 1);
  }
  for (const char* source :
       {"Client /1", "Client/ 1", "Client(comment)", "Client (first)(second)",
        "Client\nOther", "Client (bad\ncomment)"}) {
    const auto invalid = parser->parse(source, cursiv::kNoCancel);
    CHECK(!invalid.accepted || invalid.cst().recovered() ||
          !invalid.diagnostics.empty());
  }
}
}  // namespace audit_regressions
