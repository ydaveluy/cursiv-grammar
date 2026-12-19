// The corpus lane: every document in example/ builds clean -- no repair, no
// diagnostic -- and lands on a Program root; one document's field values are
// read back to catch a converter that silently yields the wrong number, and
// GOSUB/GOTO resolve through the same document pipeline the linker uses.

#include <cstdio>
#include <memory>
#include <span>
#include <string>

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/syntax-tree/AstNode.hpp"
#include "cursiv/validation/Diagnostic.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/DocumentBuilder.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "robotwars/CoreServices.hpp"
#include "robotwars/ast.hpp"

namespace {

namespace ast = robotwars::ast;

template <class T>
const T* as(const cursiv::AstNode* node) {
  return node != nullptr && node->type == &cursiv::kAstTypeTag<T>
             ? static_cast<const T*>(node)
             : nullptr;
}

struct World {
  cursiv::CoreLanguage<robotwars::RobotwarsCoreServices,
                       robotwars::RobotwarsSharedCoreServices>
      language = cursiv::createLanguage<robotwars::RobotwarsCoreServices,
                                        robotwars::RobotwarsSharedCoreServices,
                                        robotwars::install_core_module>();

  mutable int opened = 0;

  // A single document, built through the full pipeline: parsed, scoped and
  // linked, which is what makes a `reference<Label>` resolve at all. Each
  // call gets its own URI: the store refuses a name already open.
  std::shared_ptr<cursiv::Document> build(
      const char* name, const char* dir = CURSIV_EXAMPLE_DIR) const {
    const std::string path = std::string(dir) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    CHECK(!text.empty());
    std::shared_ptr<cursiv::Document> document =
        language.shared->documentFactory->fromString(
            text, "file:///example/" + std::to_string(opened++) + "/" + name,
            cursiv::kNoCancel);
    language.shared->documents->addDocument(document);
    cursiv::Document* one = document.get();
    language.shared->documentBuilder->build(
        std::span<cursiv::Document* const>(&one, 1), cursiv::kNoCancel);
    return document;
  }
};

// Every file in example/, original names: fails on a repaired parse, a
// diagnostic, or a root that is not a Program.
void every_example_builds_clean(const World& world) {
  static constexpr const char* kFiles[] = {
      "bottom.robotwars",  "bottomkiller.robotwars", "dragon.robotwars",
      "george.robotwars",  "mover.robotwars",        "random.robotwars",
      "scanner.robotwars", "target.robotwars",       "test.robotwars",
  };
  for (const char* name : kFiles) {
    const std::shared_ptr<cursiv::Document> document = world.build(name);
    for (const cursiv::Diagnostic& d : document->diagnostics)
      std::fprintf(stderr, "FAIL %s: %s\n", name,
                   std::string(d.message).c_str());
    CHECK(document->diagnostics.empty());
    CHECK(!document->parseResult.cst().recovered());
    CHECK(document->parseResult.value != nullptr &&
          document->parseResult.value->type ==
              &cursiv::kAstTypeTag<ast::Program>);
  }
}

// bottom.robotwars, item by item: labels, comments, every statement kind but
// the accumulator, a negative number literal, a binary chain, and both
// GOSUB/GOTO resolving to the label they name.
void field_values_of_bottom(const World& world) {
  const std::shared_ptr<cursiv::Document> document =
      world.build("bottom.robotwars");
  CHECK(document->diagnostics.empty());

  const auto* program = document->parseResult.valueAs<ast::Program>();
  CHECK(program != nullptr);
  if (program == nullptr) return;

  CHECK(program->items.size() == 22);
  if (program->items.size() != 22) return;

  const auto* label = as<ast::Label>(program->items[2]);
  CHECK(label != nullptr && label->name == "BOTTOM");

  const auto* to1 = as<ast::ToStatement>(program->items[3]);
  CHECK(to1 != nullptr && to1->targets.size() == 1 &&
        to1->targets[0] == ast::Register::speedy);
  const auto* n250 = to1 != nullptr ? as<ast::NumberLit>(to1->value) : nullptr;
  CHECK(n250 != nullptr && !n250->negative && n250->value == 250);

  const auto* if1 = as<ast::IfStatement>(program->items[4]);
  CHECK(if1 != nullptr);
  if (if1 != nullptr) {
    const auto* left = as<ast::RegisterRef>(if1->condition->left);
    CHECK(left != nullptr && left->reg == ast::Register::y);
    CHECK(if1->condition->op == ast::Comparison::less);
    const auto* right = as<ast::NumberLit>(if1->condition->right);
    CHECK(right != nullptr && right->value == 240);
    const auto* body = as<ast::GotoStatement>(if1->body);
    CHECK(body != nullptr && body->target.refText == "BOTTOM");
    CHECK(body != nullptr && body->target.get() == label);
  }

  // A leading sign is the number's own, not a unary operator.
  const auto* to2 = as<ast::ToStatement>(program->items[8]);
  const auto* neg100 =
      to2 != nullptr ? as<ast::NumberLit>(to2->value) : nullptr;
  CHECK(neg100 != nullptr && neg100->negative && neg100->value == 100);

  const auto* gosub = as<ast::GosubStatement>(program->items[9]);
  const auto* scanLabel = as<ast::Label>(program->items[18]);
  CHECK(gosub != nullptr && scanLabel != nullptr &&
        gosub->target.get() == scanLabel);

  const auto* lastGoto = as<ast::GotoStatement>(program->items[16]);
  const auto* moveleftLabel = as<ast::Label>(program->items[7]);
  CHECK(lastGoto != nullptr && moveleftLabel != nullptr &&
        lastGoto->target.get() == moveleftLabel);

  // `IF RADAR < 0, 0 - RADAR TO SHOT`: a COMMA separator, then a binary
  // chain as the TO value.
  const auto* if2 = as<ast::IfStatement>(program->items[20]);
  CHECK(if2 != nullptr);
  if (if2 != nullptr) {
    const auto* to3 = as<ast::ToStatement>(if2->body);
    CHECK(to3 != nullptr && to3->targets.size() == 1 &&
          to3->targets[0] == ast::Register::shot);
    const auto* chain =
        to3 != nullptr ? as<ast::BinaryExpr>(to3->value) : nullptr;
    CHECK(chain != nullptr && chain->op == ast::Operation::subtract);
    if (chain != nullptr) {
      const auto* l = as<ast::NumberLit>(chain->left);
      const auto* r = as<ast::RegisterRef>(chain->right);
      CHECK(l != nullptr && !l->negative && l->value == 0);
      CHECK(r != nullptr && r->reg == ast::Register::radar);
    }
  }

  CHECK(as<ast::EndSubStatement>(program->items[21]) != nullptr);
}

// `unary.robotwars`: the leading-operator expression, all four operators.
void field_values_of_unary(const World& world) {
  const std::shared_ptr<cursiv::Document> document =
      world.build("unary.robotwars", CURSIV_TEST_DIR);
  CHECK(document->diagnostics.empty());
  CHECK(!document->parseResult.cst().recovered());

  const auto* program = document->parseResult.valueAs<ast::Program>();
  CHECK(program != nullptr);
  if (program == nullptr) return;

  static constexpr ast::Operation kOps[] = {
      ast::Operation::multiply, ast::Operation::divide, ast::Operation::add,
      ast::Operation::subtract};
  // Two header comments, the START label, then the four TO statements.
  if (program->items.size() < 7) {
    CHECK(program->items.size() >= 7);
    return;
  }
  for (int i = 0; i < 4; ++i) {
    const auto* to = as<ast::ToStatement>(program->items[3 + i]);
    CHECK(to != nullptr);
    const auto* unary = to != nullptr ? as<ast::UnaryExpr>(to->value) : nullptr;
    CHECK(unary != nullptr && unary->op == kOps[i]);
  }
}

void native_manual_cases(const World& world) {
  const auto result = world.language.language.parser->parse(
      "START ;label comment\na to b ;This stores a in b\n* 5 + 3 to a\n",
      cursiv::kNoCancel);
  CHECK(result.accepted && !result.cst().recovered() &&
        result.diagnostics.empty());
  const auto* program = result.valueAs<ast::Program>();
  CHECK(program && program->items.size() == 5);
  if (!program || program->items.size() != 5) return;
  const auto* label = as<ast::Label>(program->items[0]);
  const auto* comment1 = as<ast::Comment>(program->items[1]);
  const auto* comment2 = as<ast::Comment>(program->items[3]);
  CHECK(label && label->name == "START");
  CHECK(comment1 && comment1->text == ";label comment");
  CHECK(comment2 && comment2->text == ";This stores a in b");
  const auto* store = as<ast::ToStatement>(program->items[4]);
  const auto* chain = store ? as<ast::BinaryExpr>(store->value) : nullptr;
  const auto* unary = chain ? as<ast::UnaryExpr>(chain->left) : nullptr;
  const auto* three = chain ? as<ast::NumberLit>(chain->right) : nullptr;
  CHECK(chain && chain->op == ast::Operation::add && unary &&
        unary->op == ast::Operation::multiply && three && three->value == 3);
}

void native_constraints(const World& world) {
  const auto build = [&](const std::string& text) {
    auto doc = world.language.shared->documentFactory->fromString(
        text,
        "file:///native-limits/" + std::to_string(world.opened++) +
            ".robotwars",
        cursiv::kNoCancel);
    world.language.shared->documents->addDocument(doc);
    cursiv::Document* one = doc.get();
    world.language.shared->documentBuilder->build(
        std::span<cursiv::Document* const>(&one, 1), cursiv::kNoCancel);
    return doc;
  };
  const auto valid = build("-1024 to speedx\n+1024 to speedy\n");
  CHECK(valid->diagnostics.empty() && !valid->parseResult.cst().recovered());
  for (const std::string source :
       {"1025 TO A\n", "-1025 TO A\n", "AIM\n", "TO\n",
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ123456\n"}) {
    const auto invalid = build(source);
    CHECK(!invalid->diagnostics.empty());
  }
}

// A condition controls the next instruction, even across comment-only lines.
// Keep these comments on the condition and later trailing comments in Program.
void comments_before_controlled_instruction(const World& world) {
  for (const std::string source :
       {"IF A=1\n;first\n2 TO B\n", "IF A=1 ;first\n\n;second\n2 TO B\n",
        "IF A=1, ;first\n2 TO B ;after\n", "IF A=1.\n;first\n2 TO B\n"}) {
    const auto parsed =
        world.language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(parsed.accepted && parsed.diagnostics.empty() &&
          !parsed.cst().recovered() && parsed.cst().text() == source);
    const auto* program = parsed.valueAs<ast::Program>();
    CHECK(program && !program->items.empty());
    if (!program || program->items.empty()) continue;
    const auto* condition = as<ast::IfStatement>(program->items[0]);
    CHECK(condition && condition->parent == program);
    if (!condition) continue;
    CHECK(condition->comments.size() ==
          (source.find(";second") == std::string::npos ? 1 : 2));
    if (!condition->comments.empty()) {
      CHECK(condition->comments[0]->text == ";first");
      CHECK(condition->comments[0]->parent == condition);
    }
    const auto* body = as<ast::ToStatement>(condition->body);
    const auto* value = body ? as<ast::NumberLit>(body->value) : nullptr;
    CHECK(body && body->parent == condition && body->targets.size() == 1 &&
          body->targets[0] == ast::Register::b);
    CHECK(value && value->value == 2 && value->parent == body);
    if (source.find(";after") != std::string::npos) {
      CHECK(program->items.size() == 2);
      const auto* after = program->items.size() == 2
                              ? as<ast::Comment>(program->items[1])
                              : nullptr;
      CHECK(after && after->text == ";after" && after->parent == program);
    } else {
      CHECK(program->items.size() == 1);
    }
  }
  for (const std::string prefix : {"< 1", "> 1", "=", "#"}) {
    const std::string source = prefix + " ;guard\n;body\n2 TO A\n";
    const auto parsed =
        world.language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(parsed.accepted && parsed.diagnostics.empty() &&
          !parsed.cst().recovered() && parsed.cst().text() == source);
    const auto* program = parsed.valueAs<ast::Program>();
    const auto* guard = program && program->items.size() == 1
                            ? as<ast::AccumStatement>(program->items[0])
                            : nullptr;
    CHECK(guard && guard->comments.size() == 2 && guard->parent == program);
    if (!guard || guard->comments.size() != 2) continue;
    CHECK(guard->comments[0]->text == ";guard" &&
          guard->comments[1]->text == ";body");
    for (const auto* comment : guard->comments) CHECK(comment->parent == guard);
    CHECK(as<ast::ToStatement>(guard->body) && guard->body->parent == guard);
    CHECK((guard->operand != nullptr) == (prefix == "< 1" || prefix == "> 1"));
  }
  {
    const std::string source = "IF A=1\n;outer\nIF B=2\n;inner\n3 TO C\n";
    const auto parsed =
        world.language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(parsed.accepted && parsed.diagnostics.empty() &&
          !parsed.cst().recovered());
    const auto* program = parsed.valueAs<ast::Program>();
    const auto* outer = program && program->items.size() == 1
                            ? as<ast::IfStatement>(program->items[0])
                            : nullptr;
    const auto* inner = outer ? as<ast::IfStatement>(outer->body) : nullptr;
    CHECK(outer && outer->comments.size() == 1 && inner &&
          inner->comments.size() == 1 && inner->parent == outer);
    CHECK(inner && as<ast::ToStatement>(inner->body) &&
          inner->body->parent == inner);
  }
  for (const char* source : {"IF A=1\n;missing body\n", "# ;missing body\n",
                             "< 1\n;missing body\n"}) {
    const auto parsed =
        world.language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!parsed.accepted || parsed.cst().recovered() ||
          !parsed.diagnostics.empty());
  }
}

}  // namespace

int main() {
  const World world;

  every_example_builds_clean(world);
  field_values_of_bottom(world);
  field_values_of_unary(world);
  native_manual_cases(world);
  native_constraints(world);
  comments_before_controlled_instruction(world);

  return cursiv::test::report("robotwars_grammar_test");
}
