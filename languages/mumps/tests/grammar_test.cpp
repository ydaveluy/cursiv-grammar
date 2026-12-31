
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/validation/DocumentValidator.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "mumps/CoreServices.hpp"
#include "mumps/ast.hpp"
// The smoke test of the language: every corpus file of `example/` parses,
// clean unless it is named below as expected to fail, and a few real field
// values come back out of the AST -- not merely the shape of the tree.

#include <string>
#include <string_view>

#include "cursiv/syntax-tree/AstNode.hpp"

namespace {

// AST nodes are identified by tag, not RTTI: `dynamic_cast` does not apply.
template <class T, class From>
const T* as(const From* node) {
  return (node != nullptr && node->type == &cursiv::kAstTypeTag<T>)
             ? static_cast<const T*>(node)
             : nullptr;
}

// `epic_questions.m` is Caché ObjectScript beyond this grammar's scope:
// `while` loops and `{...}` blocks reach no parser rule at all, and its
// `zr`/`zs` Z-commands are not a command the source language defines. It
// stays in `example/` as the out-of-scope corpus file.
constexpr std::string_view kOutOfScope[] = {"epic_questions.m"};

bool expectedOutOfScope(std::string_view name) {
  for (const std::string_view f : kOutOfScope)
    if (f == name) return true;
  return false;
}

}  // namespace

static void audit_regression() {
  const auto language = cursiv::createLanguage<mumps::MumpsCoreServices,
                                               mumps::MumpsSharedCoreServices,
                                               mumps::install_core_module>();
  const auto parse = [&](std::string_view source) {
    return cursiv::test::expectCleanParse(*language.language.parser, source,
                                          source);
  };
  parse("r\n S x=\"a\"_\"b\" W x\n");
  parse("r\n G label\n");
  {
    const auto r = parse("r\n F i=1:1:3,5,7:1:9 W i\n");
    const auto* doc = r.valueAs<mumps::ast::Document>();
    const auto* line =
        doc && doc->lines.size() == 2
            ? cursiv::ast_cast<mumps::ast::CodeLine>(doc->lines[1])
            : nullptr;
    const auto* loop =
        line && line->commands.size() == 1
            ? cursiv::ast_cast<mumps::ast::ForCommand>(line->commands[0])
            : nullptr;
    REQUIRE(loop);
    REQUIRE(loop->parameters.size() == 3);
    REQUIRE(loop->parameters[0]->step);
    REQUIRE(loop->parameters[0]->end);
    REQUIRE(!loop->parameters[1]->step);
    REQUIRE(loop->parameters[2]->end);
    CHECK(loop->commands.size() == 1);
  }
  {
    const auto r = parse("r\n E TC\n");
    const auto* doc = r.valueAs<mumps::ast::Document>();
    const auto* line =
        doc && doc->lines.size() == 2
            ? cursiv::ast_cast<mumps::ast::CodeLine>(doc->lines[1])
            : nullptr;
    REQUIRE(line);
    CHECK(line->commands.size() == 2);
  }
  {
    auto doc = language.shared->documentFactory->fromString(
        "r\n G\n", "file:///audit.m", cursiv::kNoCancel);
    REQUIRE(doc->parseResult.accepted);
    REQUIRE(!doc->parseResult.cst().recovered());
    CHECK(doc->parseResult.diagnostics.empty());
    const auto diagnostics =
        language.language.documentValidator->validateDocument(
            *doc, cursiv::kNoCancel);
    CHECK(!diagnostics.empty());
  }
  parse("r\n S x=-.5 S y=+1. W \"a\"\"b\"\n");
  {
    const std::string source = "r\n D\n . . W 1&0!1\n100(%x) S %v=1'=2\n";
    const auto r = parse(source);
    const auto* doc = r.valueAs<mumps::ast::Document>();
    const auto* plainDo =
        doc && doc->lines.size() == 4
            ? cursiv::ast_cast<mumps::ast::CodeLine>(doc->lines[1])
            : nullptr;
    const auto* call =
        plainDo && plainDo->commands.size() == 1
            ? cursiv::ast_cast<mumps::ast::DoCommand>(plainDo->commands[0])
            : nullptr;
    const auto* nested =
        doc && doc->lines.size() == 4
            ? cursiv::ast_cast<mumps::ast::CodeLine>(doc->lines[2])
            : nullptr;
    const auto* write =
        nested && nested->commands.size() == 1
            ? cursiv::ast_cast<mumps::ast::WriteCommand>(nested->commands[0])
            : nullptr;
    const auto* orExpr =
        write && write->args.size() == 1
            ? cursiv::ast_cast<mumps::ast::BinaryExpression>(write->args[0])
            : nullptr;
    const auto* andExpr =
        orExpr ? cursiv::ast_cast<mumps::ast::BinaryExpression>(orExpr->left)
               : nullptr;
    const auto* label =
        doc && doc->lines.size() == 4
            ? cursiv::ast_cast<mumps::ast::CodeLine>(doc->lines[3])
            : nullptr;
    REQUIRE(call);
    CHECK(call->name.empty());
    REQUIRE(nested);
    CHECK(nested->level == 2);
    REQUIRE(orExpr);
    CHECK(orExpr->op == mumps::ast::Operator::or_);
    REQUIRE(andExpr);
    CHECK(andExpr->op == mumps::ast::Operator::and_);
    CHECK(andExpr->parent == orExpr);
    REQUIRE(label);
    CHECK(label->label == "100");
    CHECK(label->params.size() == 1);
  }
  {
    const auto r =
        parse("r\n D  W 1\n I  W 2\n K  N\n K (a,b) N (a,b)\n I a=b,c=d W 1\n");
    const auto* doc = r.valueAs<mumps::ast::Document>();
    const auto* d = doc && doc->lines.size() == 6
                        ? cursiv::ast_cast<mumps::ast::CodeLine>(doc->lines[1])
                        : nullptr;
    const auto* doCmd =
        d && d->commands.size() == 2
            ? cursiv::ast_cast<mumps::ast::DoCommand>(d->commands[0])
            : nullptr;
    const auto* i = doc && doc->lines.size() == 6
                        ? cursiv::ast_cast<mumps::ast::CodeLine>(doc->lines[2])
                        : nullptr;
    const auto* ifCmd =
        i && i->commands.size() == 1
            ? cursiv::ast_cast<mumps::ast::IfCommand>(i->commands[0])
            : nullptr;
    const auto* x = doc && doc->lines.size() == 6
                        ? cursiv::ast_cast<mumps::ast::CodeLine>(doc->lines[4])
                        : nullptr;
    const auto* kill =
        x && x->commands.size() == 2
            ? cursiv::ast_cast<mumps::ast::KillCommand>(x->commands[0])
            : nullptr;
    const auto* newCmd =
        x && x->commands.size() == 2
            ? cursiv::ast_cast<mumps::ast::NewCommand>(x->commands[1])
            : nullptr;
    const auto* m = doc && doc->lines.size() == 6
                        ? cursiv::ast_cast<mumps::ast::CodeLine>(doc->lines[5])
                        : nullptr;
    const auto* multi =
        m && m->commands.size() == 1
            ? cursiv::ast_cast<mumps::ast::IfCommand>(m->commands[0])
            : nullptr;
    REQUIRE(doCmd);
    CHECK(doCmd->name.empty());
    REQUIRE(ifCmd);
    REQUIRE(!ifCmd->condition);
    REQUIRE(ifCmd->command);
    REQUIRE(kill);
    REQUIRE(kill->exclusive);
    REQUIRE(kill->args.size() == 2);
    REQUIRE(newCmd);
    REQUIRE(newCmd->exclusive);
    REQUIRE(newCmd->args.size() == 2);
    REQUIRE(multi);
    CHECK(multi->moreConditions.size() == 1);
  }
  {
    const auto r = parse(
        "r\n QUIT c\n DO c\n KILL c\n NEW c\n Q:c c\n Q ;end\n"
        " H c\n H:c  Q\n");
    const auto* doc = r.valueAs<mumps::ast::Document>();
    REQUIRE(doc && doc->lines.size() == 9);
    const auto& lines = doc->lines;
    const auto command = [&](std::size_t i) -> const mumps::ast::Command* {
      const auto* line = cursiv::ast_cast<mumps::ast::CodeLine>(lines[i]);
      return line && line->commands.size() == 1 ? line->commands[0] : nullptr;
    };
    const auto* quit = cursiv::ast_cast<mumps::ast::QuitCommand>(command(1));
    const auto* call = cursiv::ast_cast<mumps::ast::DoCommand>(command(2));
    const auto* kill = cursiv::ast_cast<mumps::ast::KillCommand>(command(3));
    const auto* local = cursiv::ast_cast<mumps::ast::NewCommand>(command(4));
    const auto* conditional =
        cursiv::ast_cast<mumps::ast::QuitCommand>(command(5));
    const auto* bare = cursiv::ast_cast<mumps::ast::QuitCommand>(command(6));
    REQUIRE(quit);
    const auto* value = cursiv::ast_cast<mumps::ast::Variable>(quit->value);
    CHECK(value && value->name == "c");
    CHECK(call && call->name == "c");
    CHECK(kill && kill->args.size() == 1);
    CHECK(local && local->args.size() == 1);
    CHECK(conditional && conditional->postcondition && conditional->value);
    CHECK(bare && !bare->value);
    const auto* hang = cursiv::ast_cast<mumps::ast::HangCommand>(command(7));
    REQUIRE(hang);
    const auto* duration =
        cursiv::ast_cast<mumps::ast::Variable>(hang->duration);
    CHECK(duration && duration->name == "c");
    const auto* last = cursiv::ast_cast<mumps::ast::CodeLine>(lines[8]);
    REQUIRE(last && last->commands.size() == 2);
    const auto* halt =
        cursiv::ast_cast<mumps::ast::HaltCommand>(last->commands[0]);
    CHECK(halt && halt->postcondition);
    CHECK(cursiv::ast_cast<mumps::ast::QuitCommand>(last->commands[1]));
  }
  // One space comes before the value of a QUIT, two before the next command.
  {
    const auto r = parse("r\n Q x\n Q  Q\n");
    std::string found;
    for (const auto* node : r.nodes())
      if (const auto* quit = cursiv::ast_cast<mumps::ast::QuitCommand>(node))
        found += quit->value ? "value " : "alone ";
    CHECK(found == "value alone alone ");
  }
  for (const auto source :
       {"r\n W 1'=2,1'[2,1']2,1']]2,1'&0,1'!0\n", "r\n F i=1:1:3 I i>1 W i\n",
        "r\n F d=1:1:3 W d\n", "r\n F  D  Q\n", "r\n D ^%R(1+2) Q 1+2\n",
        "r\n H 1+2\n", "r\n Q:c  W 1\n D  G lab\n NEW  W 1\n KILL  G lab\n",
        "r\n Q \tc\n Q \t;end\n"}) {
    parse(source);
  }
  for (const auto source : {"r\n Q:c W 1\n", "r\n D G lab\n", "r\n NEW W 1\n",
                            "r\n KILL G lab\n"}) {
    const auto result =
        language.language.parser->parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<mumps::MumpsCoreServices,
                                               mumps::MumpsSharedCoreServices,
                                               mumps::install_core_module>();

  constexpr std::string_view kFiles[] = {
      "epic_questions.m", "fibonacci.m", "for.m",   "hello.m",      "hello2.m",
      "hello3.m",         "horolog.m",   "math1.m", "sampleproc.m", "set.m"};

  for (const std::string_view name : kFiles) {
    const std::string path =
        std::string(CURSIV_EXAMPLE_DIR) + "/" + std::string(name);
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    if (expectedOutOfScope(name)) {
      const cursiv::ParseResult refused =
          language.language.parser->parse(text, cursiv::kNoCancel);
      CHECK(refused.cst().recovered() || !refused.diagnostics.empty());
      continue;
    }
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, name);
    const auto* const root = result.valueAs<mumps::ast::Document>();
    CHECK(root != nullptr);
  }

  // Real field values, not merely the tree's shape: fibonacci.m.
  {
    const std::string text = cursiv::test::readFile(
        std::string(CURSIV_EXAMPLE_DIR) + "/fibonacci.m");
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& doc = *static_cast<const mumps::ast::Document*>(result.value);
    REQUIRE(doc.lines.size() == 4);

    const auto* head = as<mumps::ast::CodeLine>(doc.lines[0]);
    REQUIRE(head != nullptr);
    CHECK(head->label == "FIBONACCI");
    CHECK(head->commands.empty());

    const auto* setLine = as<mumps::ast::CodeLine>(doc.lines[1]);
    REQUIRE(setLine != nullptr);
    REQUIRE(setLine->commands.size() == 1);
    const auto* setCmd = as<mumps::ast::SetCommand>(setLine->commands[0]);
    REQUIRE(setCmd != nullptr);
    REQUIRE(setCmd->assigns.size() == 1);
    REQUIRE(setCmd->assigns[0]->targets.size() == 2);
    REQUIRE(setCmd->assigns[0]->targets[0]->type ==
            &cursiv::kAstTypeTag<mumps::ast::Variable>);
    const auto* one = as<mumps::ast::NumberLiteral>(setCmd->assigns[0]->value);
    REQUIRE(one != nullptr);
    CHECK(one->value == 1.0);

    const auto* forLine = as<mumps::ast::CodeLine>(doc.lines[2]);
    REQUIRE(forLine != nullptr);
    REQUIRE(forLine->commands.size() == 1);
    const auto* forCmd = as<mumps::ast::ForCommand>(forLine->commands[0]);
    REQUIRE(forCmd != nullptr);
    REQUIRE(forCmd->commands.size() == 5);
    const auto* quit = as<mumps::ast::QuitCommand>(forCmd->commands[4]);
    REQUIRE(quit != nullptr);
    REQUIRE(quit->postcondition != nullptr);
    const auto* cond = as<mumps::ast::BinaryExpression>(quit->postcondition);
    REQUIRE(cond != nullptr);
    CHECK(cond->op == mumps::ast::Operator::gt);
  }

  // Constructs the corpus never exercises, but this language accepts:
  // BREAK/KILL/MERGE/VIEW/XECUTE, the bare keyword commands, a subscripted
  // global, `&`, `'>`/`'<`, string concatenation, a function argument that
  // is a string literal, and dot-nested commands under DO.
  {
    const std::string text =
        cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/coverage.m");
    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& doc = *static_cast<const mumps::ast::Document*>(result.value);

    const auto* decl = as<mumps::ast::RoutineDecl>(doc.lines[0]);
    REQUIRE(decl != nullptr);
    REQUIRE(decl->percent);
    CHECK(decl->name == "coverage");
    REQUIRE(decl->params.size() == 3);

    const auto* mergeLine = as<mumps::ast::CodeLine>(doc.lines[3]);
    const auto* merge =
        mergeLine != nullptr && mergeLine->commands.size() == 1
            ? as<mumps::ast::MergeCommand>(mergeLine->commands[0])
            : nullptr;
    REQUIRE(merge != nullptr);
    REQUIRE(merge->pairs.size() == 2);

    const auto* closeLine = as<mumps::ast::CodeLine>(doc.lines[9]);
    const auto* other =
        closeLine != nullptr && closeLine->commands.size() == 1
            ? as<mumps::ast::OtherCommand>(closeLine->commands[0])
            : nullptr;
    REQUIRE(other != nullptr);
    REQUIRE(!other->keyword.empty());

    const auto* subLine = as<mumps::ast::CodeLine>(doc.lines[21]);
    const auto* glob = subLine != nullptr && subLine->commands.size() == 1
                           ? as<mumps::ast::SetCommand>(subLine->commands[0])
                           : nullptr;
    const auto* target =
        glob != nullptr && glob->assigns.size() == 1
            ? as<mumps::ast::Variable>(glob->assigns[0]->targets[0])
            : nullptr;
    REQUIRE(target != nullptr);
    REQUIRE(target->global);
    CHECK(target->name == "glb");
    REQUIRE(target->subscripts.size() == 2);

    const auto* concatLine = as<mumps::ast::CodeLine>(doc.lines[25]);
    const auto* concatSet =
        concatLine != nullptr && concatLine->commands.size() == 1
            ? as<mumps::ast::SetCommand>(concatLine->commands[0])
            : nullptr;
    const auto* concatExpr =
        concatSet != nullptr
            ? as<mumps::ast::BinaryExpression>(concatSet->assigns[0]->value)
            : nullptr;
    REQUIRE(concatExpr != nullptr);
    CHECK(concatExpr->op == mumps::ast::Operator::concat);

    const auto* fnLine = as<mumps::ast::CodeLine>(doc.lines[26]);
    const auto* fnSet = fnLine != nullptr && fnLine->commands.size() == 1
                            ? as<mumps::ast::SetCommand>(fnLine->commands[0])
                            : nullptr;
    const auto* fn =
        fnSet != nullptr
            ? as<mumps::ast::FunctionCall>(fnSet->assigns[0]->value)
            : nullptr;
    const auto* strArg = fn != nullptr && !fn->args.empty()
                             ? as<mumps::ast::StringArg>(fn->args[0])
                             : nullptr;
    REQUIRE(strArg != nullptr);
    CHECK(strArg->value == "abcde");

    const auto* doLine = as<mumps::ast::CodeLine>(doc.lines[27]);
    const auto* doCmd = doLine != nullptr && doLine->commands.size() == 1
                            ? as<mumps::ast::DoCommand>(doLine->commands[0])
                            : nullptr;
    REQUIRE(doCmd != nullptr);
    CHECK(doCmd->name == "sub");
    REQUIRE(doCmd->params.size() == 2);

    const auto* nestedLine = as<mumps::ast::CodeLine>(doc.lines[28]);
    REQUIRE(nestedLine != nullptr);
    REQUIRE(nestedLine->commands.size() == 1);
    CHECK(as<mumps::ast::SetCommand>(nestedLine->commands[0]) != nullptr);
  }

  // No precedence, strictly left to right (ANSI X11.1-1995): 10-5-2 groups
  // (10-5)-2.
  {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, " SET X=10-5-2\n");

    const auto& doc = *static_cast<const mumps::ast::Document*>(result.value);
    const auto* line = as<mumps::ast::CodeLine>(doc.lines[0]);
    const auto* set = line != nullptr && line->commands.size() == 1
                          ? as<mumps::ast::SetCommand>(line->commands[0])
                          : nullptr;
    const auto* outer =
        set != nullptr && set->assigns.size() == 1
            ? as<mumps::ast::BinaryExpression>(set->assigns[0]->value)
            : nullptr;
    const auto* inner = outer != nullptr
                            ? as<mumps::ast::BinaryExpression>(outer->left)
                            : nullptr;
    REQUIRE(outer != nullptr);
    CHECK(outer->op == mumps::ast::Operator::subtract);
    REQUIRE(inner != nullptr);
    CHECK(inner->op == mumps::ast::Operator::subtract);
    CHECK(as<mumps::ast::NumberLiteral>(outer->right) != nullptr);
  }

  // `FIBONACCI ; ...` is a line, label then line start (GT.M Programmer's
  // Guide, "Routines"; the .g4's `line` tries `code` before `routinedecl`);
  // only a name with nothing after it, no line start, is a routine header.
  {
    const cursiv::ParseResult result = cursiv::test::expectCleanParse(
        *language.language.parser, "NAME\n QUIT\nLOOP \n QUIT\n");

    const auto& doc = *static_cast<const mumps::ast::Document*>(result.value);
    REQUIRE(doc.lines.size() == 4);
    const auto* header = as<mumps::ast::RoutineDecl>(doc.lines[0]);
    REQUIRE(header != nullptr);
    CHECK(header->name == "NAME");
    const auto* label = as<mumps::ast::CodeLine>(doc.lines[2]);
    REQUIRE(label != nullptr);
    CHECK(label->label == "LOOP");
    CHECK(label->commands.empty());
  }

  {
    const auto parsed = cursiv::test::expectCleanParse(
        *language.language.parser,
        " set ^global(1)=1\n set &external=2\n set local=3\n");
    unsigned globals = 0, externals = 0, locals = 0;
    for (const auto* node : parsed.nodes())
      if (const auto* variable = cursiv::ast_cast<mumps::ast::Variable>(node)) {
        globals += variable->global && !variable->extrinsic &&
                   variable->name == "global";
        externals += variable->extrinsic && !variable->global &&
                     variable->name == "external";
        locals += !variable->extrinsic && !variable->global &&
                  variable->name == "local";
      }

    CHECK(globals == 1);
    CHECK(externals == 1);
    CHECK(locals == 1);
  }
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  audit_regression();
  the_examples_parse();
  return cursiv::test::report("mumps_grammar_test");
}
