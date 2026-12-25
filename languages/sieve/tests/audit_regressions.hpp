#pragma once
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/Document.hpp"
#include "sieve/CoreServices.hpp"
#include "sieve/Values.hpp"
#include "sieve/ast.hpp"
#include "sieve/generated/Sieve/Module.hpp"
namespace audit_regressions {
template <class T>
T* as(cursiv::AstNode* p) {
  return p && p->type == &cursiv::kAstTypeTag<T> ? static_cast<T*>(p) : nullptr;
}
inline void run() {
  auto parser = sieve::generated::Sieve::createParser();

  namespace ast = sieve::ast;
  cursiv::test::expectCleanParse(
      *parser, "/* hi */ redirect \"\"; if size :over 2k { discard; }");

  {
    const std::string source =
        "redirect text: # header\n  leading\n\n# "
        "literal\n/* data */\n..dot\n.end\n.\n;";
    const auto result = cursiv::test::expectCleanParse(*parser, source);

    const auto* root = result.valueAs<ast::Script>();
    CHECK(root && root->commands.size() == 1);
    const auto* args = root && root->commands.size() == 1
                           ? root->commands[0]->arguments
                           : nullptr;
    const auto* string = args && args->items.size() == 1
                             ? cursiv::ast_cast<ast::String>(args->items[0])
                             : nullptr;
    CHECK(string && string->raw == source.substr(9, source.size() - 10));
    CHECK(string && string->parent == args);
    CHECK(string &&
          sieve::string_value(*string) ==
              "  leading\r\n\r\n# literal\r\n/* data */\r\n.dot\r\n.end\r\n");
  }
  {
    const std::string source =
        "redirect \"a\\\"b\\\\c\\q\"; if size :over 18446744073709551615 {}";
    const auto result = cursiv::test::expectCleanParse(*parser, source);
    const auto* root = result.valueAs<ast::Script>();
    CHECK(root && root->commands.size() == 2);
    if (root && root->commands.size() == 2) {
      const auto* string =
          cursiv::ast_cast<ast::String>(root->commands[0]->arguments->items[0]);
      CHECK(string && sieve::string_value(*string) == "a\"b\\cq");
      const auto* test = root->commands[1]->arguments->tests[0];
      const auto* tag = cursiv::ast_cast<ast::Tag>(test->arguments->items[0]);
      const auto* number =
          cursiv::ast_cast<ast::Number>(test->arguments->items[1]);
      CHECK(tag && tag->text == ":over" && tag->parent == test->arguments);
      CHECK(number && number->text == "18446744073709551615" &&
            sieve::number_value(*number) == UINT64_MAX);
    }
  }
  for (const std::string source :
       {"", "# comment\r hidden\n", "/* comment */"}) {
    const auto result = cursiv::test::expectCleanParse(*parser, source, source);
    const auto* root = result.valueAs<ast::Script>();
    CHECK(root && root->commands.empty());
  }
  const auto language = cursiv::createLanguage<sieve::SieveCoreServices,
                                               sieve::SieveSharedCoreServices,
                                               sieve::install_core_module>();
  for (const auto& [source, code] :
       {std::pair{"if true;", "sieve.block"},
        {"else {}", "sieve.branch"},
        {"if allof () {}", "sieve.test-arguments"},
        {"if allof true {}", "sieve.test-arguments"},
        {"if not (true) {}", "sieve.test-arguments"},
        {"if (true) {}", "sieve.command-arguments"},
        {"require [];", "sieve.string-list"},
        {"if size :over 18446744073709551616 {}", "sieve.number"},
        {"redirect;", "sieve.command-arguments"},
        {"require \"fileinto\"; fileinto [\"Box\"];",
         "sieve.command-arguments"},
        {"if true {} else {}", ""},
        {"redirect text: # header\r words\n\n.\n;", ""}}) {
    cursiv::Document document(cursiv::TextDocument::create(
        "memory:sieve-values", "sieve", 0, source));
    document.language = &language.language;
    document.parseResult =
        parser->parse(document.textDocument().getText(), cursiv::kNoCancel);
    CHECK(document.parseResult.accepted &&
          !document.parseResult.cst().recovered());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            document, cursiv::kNoCancel);
    CHECK(diagnostics.size() == (std::string_view(code).empty() ? 0 : 1));
    if (diagnostics.size() == 1) {
      CHECK(diagnostics[0].code && diagnostics[0].code->string() == code &&
            diagnostics[0].range.end > diagnostics[0].range.begin &&
            diagnostics[0].range.end <= std::string_view(source).size());
    }
  }
}
}  // namespace audit_regressions
