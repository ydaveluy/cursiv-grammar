
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "modern_cases.hpp"
#include "native_followup.hpp"
#include "scala/CoreServices.hpp"
#include "scala/ast.hpp"
#include "unicode_source_cases.hpp"
// The smoke test of the language: every document under `example/` and
// `tests/` parses clean (no recovery) and builds a CompilationUnit.

#include <cstddef>
#include <filesystem>
#include <initializer_list>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/syntax-tree/AstReflection.hpp"
#include "cursiv/syntax-tree/ParseResult.hpp"

namespace {

namespace ast = scala::ast;

template <class T>
T* as(const cursiv::AstReflection& reflection, cursiv::AstNode* n) {
  return (n != nullptr && reflection.isInstance(*n, &cursiv::kAstTypeTag<T>))
             ? static_cast<T*>(n)
             : nullptr;
}

// A parse kept alive with its text: the AST holds views into it.
struct Parsed {
  std::string text;
  cursiv::ParseResult result;
  Parsed(const cursiv::Parser& parser, std::string source)
      : text(std::move(source)),
        result(cursiv::test::expectCleanParse(parser, text, text)) {}
  Parsed(Parsed&&) = delete;
};

// The members of `object T { ... }`, or null.
ast::ClassTemplate* object_body(const Parsed& p,
                                const cursiv::AstReflection& reflection) {
  ast::CompilationUnit* const u = p.result.valueAs<ast::CompilationUnit>();
  if (u == nullptr || u->items.size() != 1) return nullptr;
  ast::ObjectDef* const obj = as<ast::ObjectDef>(reflection, u->items[0]);
  return obj != nullptr ? obj->templateOpt : nullptr;
}

ast::Expr* value_of(const Parsed& p, const cursiv::AstReflection& reflection) {
  ast::ClassTemplate* const body = object_body(p, reflection);
  if (body == nullptr || body->members.size() != 1) return nullptr;
  ast::PatDef* const def = as<ast::PatDef>(reflection, body->members[0]);
  return def != nullptr ? def->value : nullptr;
}

ast::Block* def_block(const Parsed& p,
                      const cursiv::AstReflection& reflection) {
  ast::ClassTemplate* const body = object_body(p, reflection);
  ast::DefDef* const def = body == nullptr || body->members.size() != 1
                               ? nullptr
                               : as<ast::DefDef>(reflection, body->members[0]);
  return def == nullptr ? nullptr : as<ast::Block>(reflection, def->value);
}

std::size_t statement_count(const ast::Block& block) {
  return block.stats.size() + (block.result != nullptr ? 1 : 0);
}

struct Grouping {
  const char* expr;
  const char* op;
  bool nestedRight;
  const char* nested;
};

// SLS §6.12.3: the first character selects the class, the last one the
// associativity. §1.2: an operator ending a line takes the next line as its
// operand; a name opening a line or following a `;` starts a new statement.
void check_precedence(const cursiv::Parser& parser,
                      const cursiv::AstReflection& reflection) {
  for (const Grouping& g : {Grouping{"a + b * c", "+", true, "*"},
                            Grouping{"a * b + c", "+", false, "*"},
                            Grouping{"a :: b :: c", "::", true, "::"},
                            Grouping{"a max b + c", "max", true, "+"},
                            Grouping{"xs :+ a :+ b", ":+", false, ":+"},
                            Grouping{"a +: b +: xs", "+:", true, "+:"},
                            Grouping{"1 #:: 2 #:: s", "#::", true, "#::"},
                            Grouping{"a +\n  b * c", "+", true, "*"}}) {
    const Parsed p(parser, std::string("object T { val x = ") + g.expr + " }");
    ast::InfixExpr* const top =
        as<ast::InfixExpr>(reflection, value_of(p, reflection));
    ast::InfixExpr* const nested =
        top == nullptr
            ? nullptr
            : as<ast::InfixExpr>(reflection,
                                 g.nestedRight ? top->right : top->left);
    REQUIRE(nested != nullptr);
    CHECK(top->op == g.op);
    CHECK(nested->op == g.nested);
  }

  const Parsed trailing(parser, "object T { val x = a +\n }");
  ast::PostfixExpr* const postfix =
      as<ast::PostfixExpr>(reflection, value_of(trailing, reflection));
  REQUIRE(postfix != nullptr);
  CHECK(postfix->postfixOp == "+");

  const Parsed twoLines(parser, "object T {\n  val x = a\n  b\n}");
  ast::ClassTemplate* const body = object_body(twoLines, reflection);
  REQUIRE(body != nullptr);
  REQUIRE(body->members.size() == 2);

  const Parsed inBlock(parser,
                       "object T {\n  def f = {\n    g(x)\n    done\n  }\n}");
  ast::Block* const block = def_block(inBlock, reflection);
  REQUIRE(block != nullptr);
  CHECK(statement_count(*block) == 2);

  const Parsed semis(parser, "object T { def f = { var q = 1; q = 2; q } }");
  ast::Block* const semiBlock = def_block(semis, reflection);
  REQUIRE(semiBlock != nullptr);
  CHECK(statement_count(*semiBlock) == 3);

  const Parsed forSemi(
      parser, "object T { val x = for { x <- xs; y = x - 1 } yield y }");
  ast::ForExpr* const loop =
      as<ast::ForExpr>(reflection, value_of(forSemi, reflection));
  ast::Generator* const gen = loop == nullptr || loop->enumerators.size() != 1
                                  ? nullptr
                                  : loop->enumerators[0];
  REQUIRE(gen != nullptr);
  REQUIRE(as<ast::PathExpr>(reflection, gen->source) != nullptr);
  REQUIRE(gen->refinements.size() == 1);
  REQUIRE(as<ast::ValueDef>(reflection, gen->refinements[0]) != nullptr);

  // SLS 6.23: a function literal opening a block takes the rest of it.
  const Parsed lambda(
      parser, "object T { val x = xs.foreach { y =>\n a(y)\n b(y)\n } }");
  ast::CallExpr* const call =
      as<ast::CallExpr>(reflection, value_of(lambda, reflection));
  ast::Lambda* const literal = call == nullptr || call->args.size() != 1
                                   ? nullptr
                                   : as<ast::Lambda>(reflection, call->args[0]);
  ast::Block* const literalBody =
      literal == nullptr ? nullptr : as<ast::Block>(reflection, literal->body);
  REQUIRE(as<ast::PathExpr>(
              reflection, call == nullptr ? nullptr : call->callee) != nullptr);
  REQUIRE(literalBody != nullptr);
  CHECK(statement_count(*literalBody) == 2);

  const Parsed cases(parser, "object T { val x = xs.map { case 1 => 2 } }");
  ast::CallExpr* const mapped =
      as<ast::CallExpr>(reflection, value_of(cases, reflection));
  REQUIRE(mapped != nullptr);
  REQUIRE(mapped->args.size() == 1);
  REQUIRE(as<ast::PathExpr>(reflection, mapped->callee) != nullptr);
  REQUIRE(as<ast::MatchBlock>(reflection, mapped->args[0]) != nullptr);

  const Parsed applied(parser, "object T { val x: Map[Int, String] = y }");
  ast::ClassTemplate* const typed = object_body(applied, reflection);
  ast::PatDef* const typedDef =
      typed == nullptr || typed->members.size() != 1
          ? nullptr
          : as<ast::PatDef>(reflection, typed->members[0]);
  ast::AppliedType* const map =
      typedDef == nullptr ? nullptr
                          : as<ast::AppliedType>(reflection, typedDef->type);
  REQUIRE(map != nullptr);
  REQUIRE(map->args.size() == 2);

  // SLS §1.1: `type` is reserved, so `a.type` is a singleton type.
  const Parsed singleton(parser, "object T { val x: a.type = a }");
  ast::ClassTemplate* const holder = object_body(singleton, reflection);
  ast::PatDef* const singletonDef =
      holder == nullptr || holder->members.size() != 1
          ? nullptr
          : as<ast::PatDef>(reflection, holder->members[0]);
  ast::NamedType* const single =
      singletonDef == nullptr
          ? nullptr
          : as<ast::NamedType>(reflection, singletonDef->type);
  REQUIRE(single != nullptr);
  REQUIRE(single->isSingleton);
  CHECK(single->path->segments.empty());

  const Parsed macro(parser, "object T { def f: Int = macro Impl.f }");
  ast::ClassTemplate* const macroBody = object_body(macro, reflection);
  ast::DefDef* const macroDef =
      macroBody == nullptr || macroBody->members.size() != 1
          ? nullptr
          : as<ast::DefDef>(reflection, macroBody->members[0]);
  REQUIRE(macroDef != nullptr);
  REQUIRE(macroDef->isMacro);
  CHECK(as<ast::PathExpr>(reflection, macroDef->value) != nullptr);

  // Every definition and declaration keeps its annotations and modifiers.
  const Parsed prefixed(parser,
                        "object T {\n"
                        "  @a private[b] val x: A\n"
                        "  @a private[b] val x = y\n"
                        "  @a private[b] def f(x: A): A\n"
                        "  @a private[b] def f(x: A): A = x\n"
                        "  @a private[b] def this(x: A) = this()\n"
                        "  @a private[b] type X\n"
                        "  @a private[b] type X = A\n"
                        "  @a private[b] class C\n"
                        "  @a private[b] trait D\n"
                        "  @a private[b] object O\n}");
  ast::ClassTemplate* const prefixedBody = object_body(prefixed, reflection);
  REQUIRE(prefixedBody != nullptr);
  REQUIRE(prefixedBody->members.size() == 10);
  for (ast::Item* const member : prefixedBody->members) {
    ast::Declaration* const declaration =
        as<ast::Declaration>(reflection, member);
    REQUIRE(declaration != nullptr);
    CHECK(declaration->annotations.size() == 1);
    CHECK(declaration->modifiers ==
          std::vector<std::string_view>{"private", "b"});
  }
  CHECK(as<ast::DefDcl>(reflection, prefixedBody->members[2]) != nullptr);
  CHECK(as<ast::DefDef>(reflection, prefixedBody->members[3]) != nullptr);

  // A comment line may stand before the brace of a method body or of the
  // refinement of its result type.
  const Parsed commented(parser,
                         "object T {\n"
                         "  def f(implicit x: A)\n  // c\n  { x }\n"
                         "  def f(y: B)(implicit x: A)\n  /* c */\n  { x }\n"
                         "  def f: A\n  // c\n  { type X } = x\n}");
  ast::ClassTemplate* const commentedBody = object_body(commented, reflection);
  REQUIRE(commentedBody != nullptr);
  REQUIRE(commentedBody->members.size() == 3);
  for (const std::size_t i : {0, 1}) {
    ast::DefDef* const def =
        as<ast::DefDef>(reflection, commentedBody->members[i]);
    REQUIRE(def != nullptr);
    CHECK(def->body != nullptr);
  }
  ast::DefDef* const refined =
      as<ast::DefDef>(reflection, commentedBody->members[2]);
  REQUIRE(refined != nullptr);
  CHECK(as<ast::RefinedType>(reflection, refined->returnType) != nullptr);
  CHECK(refined->value != nullptr);

  // What follows a path decides what the path names. Alone in a pattern, only
  // a name that starts in lower case is a variable.
  const Parsed paths(parser,
                     "object T {\n  import a.b, c.d._, e.{f => g}, h._i\n"
                     "  val x = T.this.a.b(1).c\n  val y = new A.b(1).c\n"
                     "  val z = v match { case a => 1; case B => 2; "
                     "case `b` => 3; case a.b => 4; case a.B(c) => 5 }\n}");
  ast::ClassTemplate* const users = object_body(paths, reflection);
  REQUIRE(users != nullptr);
  REQUIRE(users->members.size() == 4);
  ast::Import* const imports = as<ast::Import>(reflection, users->members[0]);
  REQUIRE(imports != nullptr);
  REQUIRE(imports->clauses.size() == 4);
  CHECK(imports->clauses[0]->path->root == "a");
  CHECK(imports->clauses[0]->path->segments ==
        std::vector<std::string_view>{"b"});
  CHECK(!imports->clauses[0]->wildcard);
  CHECK(imports->clauses[1]->path->segments ==
        std::vector<std::string_view>{"d"});
  CHECK(imports->clauses[1]->wildcard);
  CHECK(imports->clauses[2]->path->segments.empty());
  CHECK(imports->clauses[2]->selectors.size() == 1);
  CHECK(imports->clauses[3]->path->segments ==
        std::vector<std::string_view>{"_i"});
  CHECK(!imports->clauses[3]->wildcard);

  ast::MemberExpr* const member = as<ast::MemberExpr>(
      reflection, as<ast::PatDef>(reflection, users->members[1])->value);
  REQUIRE(member != nullptr);
  CHECK(member->field == "c");
  ast::CallExpr* const called = as<ast::CallExpr>(reflection, member->object);
  REQUIRE(called != nullptr);
  ast::PathExpr* const callee = as<ast::PathExpr>(reflection, called->callee);
  REQUIRE(callee != nullptr);
  CHECK(callee->path->root == "T");
  CHECK(callee->path->hasThis);
  CHECK(callee->path->segments == std::vector<std::string_view>{"a", "b"});

  ast::MemberExpr* const made = as<ast::MemberExpr>(
      reflection, as<ast::PatDef>(reflection, users->members[2])->value);
  REQUIRE(made != nullptr);
  ast::NewExpr* const created = as<ast::NewExpr>(reflection, made->object);
  REQUIRE(created != nullptr);
  ast::NamedType* const parent =
      as<ast::NamedType>(reflection, created->classTemplate->firstParent);
  REQUIRE(parent != nullptr);
  CHECK(parent->path->root == "A");
  CHECK(parent->path->segments == std::vector<std::string_view>{"b"});

  ast::MatchExpr* const match = as<ast::MatchExpr>(
      reflection, as<ast::PatDef>(reflection, users->members[3])->value);
  REQUIRE(match != nullptr);
  REQUIRE(match->cases.size() == 5);
  ast::VarPattern* const variable =
      as<ast::VarPattern>(reflection, match->cases[0]->pattern);
  REQUIRE(variable != nullptr);
  CHECK(variable->name == "a");
  for (std::size_t i = 1; i != 4; ++i)
    CHECK(as<ast::StablePattern>(reflection, match->cases[i]->pattern) !=
          nullptr);
  CHECK(as<ast::ExtractorPattern>(reflection, match->cases[4]->pattern) !=
        nullptr);
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<scala::ScalaCoreServices,
                                               scala::ScalaSharedCoreServices,
                                               scala::install_core_module>();
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "object X { val a = 0xA }");

    const auto* unit = r.valueAs<scala::ast::CompilationUnit>();
    const auto* object =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<scala::ast::ObjectDef>(unit->items[0])
            : nullptr;
    const auto* def = object && object->templateOpt &&
                              object->templateOpt->members.size() == 1
                          ? cursiv::ast_cast<scala::ast::PatDef>(
                                object->templateOpt->members[0])
                          : nullptr;
    const auto* integer =
        def ? cursiv::ast_cast<scala::ast::IntLit>(def->value) : nullptr;
    REQUIRE(integer);
    CHECK(integer->text == "0xA");
  }
  {
    const auto r = cursiv::test::expectCleanParse(*language.language.parser,
                                                  "object X { val a = 12e3 }");

    const auto* unit = r.valueAs<scala::ast::CompilationUnit>();
    const auto* object =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<scala::ast::ObjectDef>(unit->items[0])
            : nullptr;
    const auto* def = object && object->templateOpt &&
                              object->templateOpt->members.size() == 1
                          ? cursiv::ast_cast<scala::ast::PatDef>(
                                object->templateOpt->members[0])
                          : nullptr;
    const auto* number =
        def ? cursiv::ast_cast<scala::ast::FloatLit>(def->value) : nullptr;
    REQUIRE(number);
    CHECK(number->text == "12e3");
  }
  {
    const auto r = cursiv::test::expectCleanParse(
        *language.language.parser,
        "object X { val y = x match { case a :: b :: c => 1 } }");

    const auto* unit = r.valueAs<scala::ast::CompilationUnit>();
    const auto* object =
        unit && unit->items.size() == 1
            ? cursiv::ast_cast<scala::ast::ObjectDef>(unit->items[0])
            : nullptr;
    const auto* def = object && object->templateOpt &&
                              object->templateOpt->members.size() == 1
                          ? cursiv::ast_cast<scala::ast::PatDef>(
                                object->templateOpt->members[0])
                          : nullptr;
    const auto* match =
        def ? cursiv::ast_cast<scala::ast::MatchExpr>(def->value) : nullptr;
    const auto* first = match && match->cases.size() == 1
                            ? cursiv::ast_cast<scala::ast::InfixPattern>(
                                  match->cases[0]->pattern)
                            : nullptr;
    const auto* second =
        first ? cursiv::ast_cast<scala::ast::InfixPattern>(first->right)
              : nullptr;
    REQUIRE(first);
    CHECK(first->op == "::");
    REQUIRE(second);
    CHECK(second->op == "::");
    CHECK(!cursiv::ast_cast<scala::ast::InfixPattern>(first->left));
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<scala::ScalaCoreServices,
                                               scala::ScalaSharedCoreServices,
                                               scala::install_core_module>();

  scala_audit::native_followup(*language.language.parser);
  scala_audit::modern_cases(language.language);
  scala_unicode_source::run(language.language, *language.shared);

  int documents = 0;
  for (const char* const dir : {CURSIV_EXAMPLE_DIR, CURSIV_TEST_DIR}) {
    for (const auto& entry : std::filesystem::directory_iterator(dir)) {
      if (!entry.is_regular_file() || entry.path().extension() != ".scala")
        continue;
      ++documents;

      const std::string text = cursiv::test::readFile(entry.path().string());
      CHECK(!text.empty());

      const cursiv::ParseResult result = cursiv::test::expectCleanParse(
          *language.language.parser, text, entry.path().filename().string());

      const auto* const root = result.valueAs<scala::ast::CompilationUnit>();
      CHECK(root != nullptr);
    }
  }

  REQUIRE(documents != 0);

  check_precedence(*language.language.parser, *language.language.astReflection);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("scala_grammar_test");
}
