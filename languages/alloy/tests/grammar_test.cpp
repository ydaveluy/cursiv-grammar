#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "alloy/CoreServices.hpp"
#include "alloy/ast.hpp"
#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

namespace ast = alloy::ast;

const cursiv::Parser& engine() {
  static const auto language =
      cursiv::createLanguage<alloy::AlloyCoreServices,
                             alloy::AlloySharedCoreServices,
                             alloy::install_core_module>();
  return *language.language.parser;
}

template <class T>
T* as(cursiv::AstNode* n) {
  return n != nullptr ? const_cast<T*>(cursiv::ast_cast<T>(n)) : nullptr;
}

struct ExpressionProbes {
  struct Owned {
    std::string source;
    cursiv::ParseResult result;

    explicit Owned(std::string_view probe)
        : source("sig A {}\nfact f { " + std::string(probe) + " }\n"),
          result(engine().parse(source, cursiv::kNoCancel)) {}
  };
  std::vector<std::unique_ptr<Owned>> owned;

  ast::Expr* parse(std::string_view probe) {
    owned.push_back(std::make_unique<Owned>(probe));
    const auto& result = owned.back()->result;
    CHECK(result.accepted && !result.cst().recovered());
    CHECK(result.diagnostics.empty());
    ast::Module* mod = as<ast::Module>(result.value);
    CHECK(mod != nullptr && mod->paragraphs.size() == 2);
    if (mod == nullptr || mod->paragraphs.size() != 2) return nullptr;
    ast::FactDecl* f = as<ast::FactDecl>(mod->paragraphs[1]);
    CHECK(f != nullptr && f->body != nullptr && f->body->exprs.size() == 1);
    if (f == nullptr || f->body == nullptr || f->body->exprs.size() != 1)
      return nullptr;
    return f->body->exprs[0];
  }
};

bool name_is(ast::Expr* e, std::string_view n) {
  ast::NameExpr* name = as<ast::NameExpr>(e);
  return name != nullptr && name->name == n;
}

ast::BinaryExpr* bin(ast::Expr* e, ast::BinOp op) {
  ast::BinaryExpr* b = as<ast::BinaryExpr>(e);
  return (b != nullptr && b->op == op) ? b : nullptr;
}

ast::UnaryExpr* un(ast::Expr* e, ast::UnaryOp op) {
  ast::UnaryExpr* u = as<ast::UnaryExpr>(e);
  return (u != nullptr && u->op == op) ? u : nullptr;
}
void dot_binds_tighter_than_box_join() {
  ExpressionProbes probes;
  ast::BoxJoinExpr* box = as<ast::BoxJoinExpr>(probes.parse("a.b[c]"));
  REQUIRE(box != nullptr && box->args.size() == 1);
  CHECK(name_is(box->args[0], "c"));
  ast::BinaryExpr* join = bin(box->callee, ast::BinOp::join);
  CHECK(join != nullptr && name_is(join->left, "a") &&
        name_is(join->right, "b"));
}
void long_chain() {
  ExpressionProbes probes;
  ast::BinaryExpr* ov =
      bin(probes.parse("~a.b[c]<:d->e&f++g"), ast::BinOp::override_);
  REQUIRE(ov != nullptr);
  CHECK(name_is(ov->right, "g"));
  ast::BinaryExpr* isect = bin(ov->left, ast::BinOp::intersect);
  REQUIRE(isect != nullptr && name_is(isect->right, "f"));
  ast::ArrowExpr* arrow = as<ast::ArrowExpr>(isect->left);
  REQUIRE(arrow != nullptr && name_is(arrow->right, "e"));
  ast::BinaryExpr* restrict_ = bin(arrow->left, ast::BinOp::domain_restrict);
  REQUIRE(restrict_ != nullptr && name_is(restrict_->right, "d"));
  ast::BoxJoinExpr* box = as<ast::BoxJoinExpr>(restrict_->left);
  REQUIRE(box != nullptr && box->args.size() == 1 &&
          name_is(box->args[0], "c"));
  ast::BinaryExpr* join = bin(box->callee, ast::BinOp::join);
  REQUIRE(join != nullptr && name_is(join->right, "b"));
  ast::UnaryExpr* transpose = un(join->left, ast::UnaryOp::transpose);
  CHECK(transpose != nullptr && name_is(transpose->operand, "a"));
}
void historical_identifiers() {
  ExpressionProbes probes;
  for (std::string_view name :
       {"\u1885x", "\u1886x", "\u30FBx", "\uFF65x", "x\u1369x", "x\u136Ax",
        "x\u136Bx", "x\u136Cx", "x\u136Dx", "x\u136Ex", "x\u136Fx", "x\u1370x",
        "x\u1371x"})
    CHECK(name_is(probes.parse(name), name));
}

void comprehension_and_block() {
  ExpressionProbes probes;
  const auto* block =
      as<ast::Block>(probes.parse("{p = FirstProc => a else b}"));
  CHECK(block && block->exprs.size() == 1);
  const auto* conditional = block && block->exprs.size() == 1
                                ? as<ast::IfExpr>(block->exprs[0])
                                : nullptr;
  const auto* condition =
      conditional ? as<ast::CompareExpr>(conditional->cond) : nullptr;
  CHECK(condition && condition->op == ast::CompareOp::eq &&
        name_is(condition->left, "p") &&
        name_is(condition->right, "FirstProc"));
  const auto* comprehension = as<ast::SetComprExpr>(probes.parse("{p:A}"));
  CHECK(comprehension && comprehension->decls.size() == 1 &&
        !comprehension->body);
}

void cardinality_tier() {
  ExpressionProbes probes;
  ast::UnaryExpr* card1 = un(probes.parse("#a++b"), ast::UnaryOp::card);
  CHECK(card1 != nullptr);
  if (card1 != nullptr) {
    ast::BinaryExpr* ov = bin(card1->operand, ast::BinOp::override_);
    CHECK(ov != nullptr && name_is(ov->left, "a") && name_is(ov->right, "b"));
  }

  ast::BinaryExpr* add = bin(probes.parse("#a+b"), ast::BinOp::add);
  CHECK(add != nullptr);
  if (add != nullptr) {
    CHECK(un(add->left, ast::UnaryOp::card) != nullptr);
    CHECK(name_is(add->right, "b"));
  }
}
void quantifier_prefix_tier() {
  ExpressionProbes probes;
  ast::UnaryExpr* some1 = un(probes.parse("some a+b"), ast::UnaryOp::some);
  CHECK(some1 != nullptr);
  if (some1 != nullptr) {
    ast::BinaryExpr* add = bin(some1->operand, ast::BinOp::add);
    CHECK(add != nullptr && name_is(add->left, "a") &&
          name_is(add->right, "b"));
  }

  ast::CompareExpr* cmp = as<ast::CompareExpr>(probes.parse("some a=b"));
  CHECK(cmp != nullptr && cmp->op == ast::CompareOp::eq);
  if (cmp != nullptr) {
    CHECK(un(cmp->left, ast::UnaryOp::some) != nullptr);
    CHECK(name_is(cmp->right, "b"));
  }
}
void general_negation_tier() {
  ExpressionProbes probes;
  ast::UnaryExpr* not1 = un(probes.parse("not a in b"), ast::UnaryOp::not_);
  CHECK(not1 != nullptr);
  if (not1 != nullptr) {
    ast::CompareExpr* cmp = as<ast::CompareExpr>(not1->operand);
    CHECK(cmp != nullptr && cmp->op == ast::CompareOp::in &&
          name_is(cmp->left, "a") && name_is(cmp->right, "b"));
  }

  ast::BinaryExpr* and_ = bin(probes.parse("not a and b"), ast::BinOp::and_);
  CHECK(and_ != nullptr);
  if (and_ != nullptr) CHECK(un(and_->left, ast::UnaryOp::not_) != nullptr);
}
void implication_tier() {
  ExpressionProbes probes;
  const auto* and_implies = as<ast::IfExpr>(probes.parse("p and q => r"));
  CHECK(and_implies && !and_implies->else_ && name_is(and_implies->then, "r") &&
        bin(and_implies->cond, ast::BinOp::and_));
  const auto* spelled = as<ast::IfExpr>(probes.parse("p implies q"));
  CHECK(spelled && !spelled->else_ && name_is(spelled->cond, "p") &&
        name_is(spelled->then, "q"));
  const auto* chain = as<ast::IfExpr>(probes.parse("p => q => r"));
  const auto* inner = chain ? as<ast::IfExpr>(chain->then) : nullptr;
  CHECK(chain && !chain->else_ && name_is(chain->cond, "p"));
  CHECK(inner && !inner->else_ && name_is(inner->cond, "q") &&
        name_is(inner->then, "r"));
  const auto* outer = as<ast::IfExpr>(probes.parse("p => q => r else s"));
  inner = outer ? as<ast::IfExpr>(outer->then) : nullptr;
  CHECK(outer && !outer->else_ && name_is(outer->cond, "p"));
  CHECK(inner && name_is(inner->cond, "q") && name_is(inner->then, "r") &&
        name_is(inner->else_, "s"));
  const auto* iff = bin(probes.parse("p => q <=> r"), ast::BinOp::iff);
  CHECK(iff && name_is(iff->right, "r") && as<ast::IfExpr>(iff->left));
}
void iff_and_or_tiers() {
  ExpressionProbes probes;
  ast::BinaryExpr* or_ = bin(probes.parse("p <=> q || r"), ast::BinOp::or_);
  CHECK(or_ != nullptr && name_is(or_->right, "r"));
  if (or_ != nullptr) CHECK(bin(or_->left, ast::BinOp::iff) != nullptr);

  ast::BinaryExpr* or_and = bin(probes.parse("a || b && c"), ast::BinOp::or_);
  CHECK(or_and != nullptr && name_is(or_and->left, "a"));
  if (or_and != nullptr) {
    ast::BinaryExpr* and_ = bin(or_and->right, ast::BinOp::and_);
    CHECK(and_ != nullptr && name_is(and_->left, "b") &&
          name_is(and_->right, "c"));
  }
}
void bodies_take_every_operator() {
  ExpressionProbes probes;
  const auto* bar =
      as<ast::QuantExpr>(probes.parse("all x: A | x.f != b && c => d else e"));
  CHECK(bar && bar->body && bar->body->exprs.size() == 1);
  const auto* choice = bar && bar->body && bar->body->exprs.size() == 1
                           ? as<ast::IfExpr>(bar->body->exprs[0])
                           : nullptr;
  CHECK(choice && name_is(choice->then, "d") && name_is(choice->else_, "e"));
  const auto* both = choice ? bin(choice->cond, ast::BinOp::and_) : nullptr;
  const auto* differs = both ? as<ast::CompareExpr>(both->left) : nullptr;
  CHECK(differs && differs->op == ast::CompareOp::neq &&
        bin(differs->left, ast::BinOp::join) && name_is(differs->right, "b"));

  const auto* let = as<ast::LetExpr>(probes.parse("let y = a | y !=< b or c"));
  CHECK(let && let->body && let->body->exprs.size() == 1 &&
        bin(let->body->exprs[0], ast::BinOp::or_));

  // Braces close the body: what follows takes the whole quantifier.
  const auto* braces =
      bin(probes.parse("all x: A { b } && c"), ast::BinOp::and_);
  CHECK(braces && as<ast::QuantExpr>(braces->left) &&
        name_is(braces->right, "c"));

  for (const char* spelled : {"a != b", "a ! = b", "a not = b"}) {
    const auto* compare = as<ast::CompareExpr>(probes.parse(spelled));
    CHECK(compare && compare->op == ast::CompareOp::neq);
  }
}
void signature_facts() {
  const auto facts = cursiv::test::expectCleanParse(
      engine(), "sig A {} { b } sig C {} run { b } for 3");
  const auto* root = facts.valueAs<ast::Module>();
  CHECK(root && root->paragraphs.size() == 3);
  if (root && root->paragraphs.size() == 3) {
    const auto* with = as<ast::SigDecl>(root->paragraphs[0]);
    const auto* without = as<ast::SigDecl>(root->paragraphs[1]);
    CHECK(with && with->facts && with->facts->exprs.size() == 1);
    CHECK(without && !without->facts);
  }

  // The block holds the facts, so no command starts with it.
  const auto command =
      engine().parse("sig A {} { b } for 3", cursiv::kNoCancel);
  CHECK(command.cst().recovered() || !command.diagnostics.empty());
}
void reserved_words_are_not_names() {
  ExpressionProbes probes;
  ast::BinaryExpr* and_ =
      bin(probes.parse("android and order"), ast::BinOp::and_);
  CHECK(and_ != nullptr && name_is(and_->left, "android") &&
        name_is(and_->right, "order"));

  const auto* implies = as<ast::IfExpr>(probes.parse("a.f and b.f => c.f"));
  CHECK(implies && !implies->else_ && bin(implies->cond, ast::BinOp::and_) &&
        bin(implies->then, ast::BinOp::join));
}

void the_examples_parse() {
  const auto language = cursiv::createLanguage<alloy::AlloyCoreServices,
                                               alloy::AlloySharedCoreServices,
                                               alloy::install_core_module>();
  for (const char* source : {"sigÉ {}", "sig$Name {}", "sig\"Name {}"}) {
    const auto result = engine().parse(source, cursiv::kNoCancel);
    for (const auto* node : result.nodes())
      CHECK(!cursiv::ast_cast<ast::SigDecl>(node));
    // The permissive command grammar preserves malformed top-level names;
    // its runtime validator must reject them as missing run/check.
    const auto validation =
        cursiv::test::validationHelper(language.language, source);
    CHECK(!validation.diagnostics.empty());
  }
  {
    cursiv::test::expectCleanParse(engine(),
                                   "sig É {} sig $Name {} sig A\"Name {}");
  }
  audit_regressions::run();
  const std::filesystem::path dir =
      std::filesystem::path(CURSIV_EXAMPLE_DIR) / "example";
  std::vector<std::filesystem::path> files;
  for (const std::filesystem::path& d :
       {dir, std::filesystem::path(CURSIV_TEST_DIR)})
    for (const auto& entry : std::filesystem::directory_iterator(d))
      if (entry.is_regular_file() && entry.path().extension() == ".als")
        files.push_back(entry.path());
  REQUIRE(!files.empty());

  for (const std::filesystem::path& file : files) {
    const std::string text = cursiv::test::readFile(file.string());
    CHECK(!text.empty());

    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, text, file.filename().string());

    const auto* const root = result.valueAs<alloy::ast::Module>();
    CHECK(root != nullptr);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  dot_binds_tighter_than_box_join();
  long_chain();
  cardinality_tier();
  comprehension_and_block();
  historical_identifiers();
  quantifier_prefix_tier();
  general_negation_tier();
  implication_tier();
  iff_and_or_tiers();
  bodies_take_every_operator();
  signature_facts();
  reserved_words_are_not_names();
  return cursiv::test::report("alloy_grammar_test");
}
