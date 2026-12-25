#pragma once
#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/parser/Parser.hpp"
#include "scala/ast.hpp"

namespace scala_audit {
namespace ast = scala::ast;
template <class T, class Result>
std::vector<const T*> nodes(const Result& result) {
  std::vector<const T*> found;
  for (const auto* node : result.nodes())
    if (const auto* value = cursiv::ast_cast<T>(node)) found.push_back(value);
  return found;
}
// Each case is read as a document, through the language's translator.
template <class Services>
void modern_cases(const Services& language) {
  struct Case {
    std::string_view name;
    std::string_view source;
  };
  static constexpr Case cases[] = {
      {"empty-lambda", R"AUDIT(object X { val f = () => 1; val g = { () => 2 } }
)AUDIT"},
      {"interpolation-trivia",
       R"AUDIT(object X { val s = s" leading $name tail "; val t = s"${ /* c */ f(1) } suffix " }
)AUDIT"},
      {"multiline-trailing-commas", R"AUDIT(object X { def f[A,
](x: A,
) = x; val p = (1, 2,
); val y = f[Int,
](1,
) }
)AUDIT"},
      {"custom-interpolation", R"AUDIT(object X { val s = raw"hello $name" }
)AUDIT"},
      {"empty-package", R"AUDIT(package p {}
)AUDIT"},
      {"empty-refinement", R"AUDIT(object X { type T = A {} }
)AUDIT"},
      {"empty-unit", R"AUDIT(
)AUDIT"},
      {"existential-separators",
       R"AUDIT(object X { type T = List[A] forSome { type A; val b: Int } }
)AUDIT"},
      {"form-feed", R"AUDIT(object X { val x = 1 }
)AUDIT"},
      {"interpolation-block", R"AUDIT(object X { val s = s"${val x=1; x}" }
)AUDIT"},
      {"interpolation-multiline",
       R"AUDIT(object X { val s = s"""hello $name ${f(1)}"""" }
)AUDIT"},
      {"interpolation-multiple", R"AUDIT(object X { val s = s"$a$b $$ $this" }
)AUDIT"},
      {"interpolation-pattern",
       R"AUDIT(object X { val y = x match { case s"$a${b}" => a } }
)AUDIT"},
      {"interpolation", R"AUDIT(object X { val s = s"hello $name ${f(1)}" }
)AUDIT"},
      {"multiline-quotes", R"AUDIT(object X { val s = """one ""quote"""" }
)AUDIT"},
      {"multiple-u",
       R"AUDIT(object X { val s = "\uuuu0041"; val c = '\uuu0041' }
)AUDIT"},
      {"octal-escape", R"AUDIT(object X { val s = "\123"; val c = '\123' }
)AUDIT"},
      {"operators-comment",
       R"AUDIT(object X { val x = a +/* first */ b; val y = a +// last
 b }
)AUDIT"},
      {"package-only", R"AUDIT(package p

)AUDIT"},
      {"slash-operator", R"AUDIT(object X { def +/(x:Int)=x; val y = a +/ b }
)AUDIT"},
      {"string-escape", R"AUDIT(object X { val s = "\u00e9"; val c = '\u00e9' }
)AUDIT"},
      {"unicode-backtick", R"AUDIT(object X { val `nom é` = 1 }
)AUDIT"},
      {"unicode-identifiers",
       R"AUDIT(object 中文 { val 变量 = 1; val Ⅳ = 2; val á = 3 }
)AUDIT"},
      {"unicode-operators", R"AUDIT(object X { def ⊕(x:Int)=x; val z = a ⊕ b }
)AUDIT"},
      {"unicode-string", R"AUDIT(object X { val s = "été 中文"; val c = 'é' }
)AUDIT"},
      {"uppercase-hex", R"AUDIT(object X { val x = 0Xff }
)AUDIT"},
      {"unicode-arrows",
       R"AUDIT(object X { val f: Int ⇒ Int = (x: Int) ⇒ x; val xs = for (x ← ys) yield x; def byName(x: ⇒ Int) = x }
)AUDIT"},
      {"varargs", R"AUDIT(object X { def f(xs:Int*) = xs; val z = f(xs: _*) }
)AUDIT"},
  };
  for (const auto& test : cases) {
    const auto result = cursiv::parseDocumentText(
        language, "file:///X.scala", test.source, cursiv::kNoCancel);
    using namespace ast;
    const auto* unit = cursiv::ast_cast<CompilationUnit>(result.value);
    CHECK(result.accepted);
    CHECK(!result.cst().recovered());
    CHECK(result.diagnostics.empty());
    CHECK(unit);
    if (test.name == "empty-unit") {
      if (!unit) continue;
      CHECK(unit->items.empty());
      CHECK(unit->packageClauses.empty());
    } else if (test.name == "package-only") {
      if (!unit) continue;
      CHECK(unit->items.empty());
      CHECK(unit->packageClauses.size() == 1);
    } else if (test.name == "empty-package") {
      const auto values = nodes<Packaging>(result);
      CHECK(values.size() == 1);
      if (values.size() != 1) continue;
      CHECK(values[0]->items.empty());
    } else if (test.name == "empty-refinement") {
      const auto values = nodes<RefinedType>(result);
      CHECK(values.size() == 1);
      if (values.size() != 1) continue;
      CHECK(values[0]->base);
      CHECK(values[0]->members.empty());
    } else if (test.name == "unicode-identifiers") {
      const auto objects = nodes<ObjectDef>(result);
      CHECK(objects.size() == 1);
      if (objects.size() != 1) continue;
      CHECK(objects[0]->name == "中文");
      for (auto name : {"变量", "Ⅳ", "á"}) {
        bool found = false;
        for (const auto* value : nodes<StableId>(result))
          found |= value->root == name;
        for (const auto* value : nodes<VarPattern>(result))
          found |= value->name == name;
        CHECK(found);
      }
    } else if (test.name == "unicode-operators" ||
               test.name == "slash-operator") {
      bool function = false, infix = false;
      const auto op = test.name == "unicode-operators" ? "⊕" : "+/";
      for (const auto* value : nodes<DefDef>(result))
        function |= value->name == op;
      for (const auto* value : nodes<InfixExpr>(result))
        infix |= value->op == op;
      CHECK(function);
      CHECK(infix);
    } else if (test.name == "operators-comment") {
      const auto values = nodes<InfixExpr>(result);
      CHECK(values.size() == 2);
      for (const auto* value : values) CHECK(value->op == "+");
    } else if (test.name == "unicode-string") {
      const auto chars = nodes<CharLit>(result);
      const auto strings = nodes<StringLit>(result);
      CHECK(chars.size() == 1);
      CHECK(strings.size() == 1);
      if (chars.size() != 1 || strings.size() != 1) continue;
      CHECK(chars[0]->text == "'é'");
      CHECK(strings[0]->text == "\"été 中文\"");
      CHECK(!strings[0]->multiline);
    } else if (test.name == "uppercase-hex") {
      const auto values = nodes<IntLit>(result);
      CHECK(nodes<PostfixExpr>(result).empty());
      CHECK(values.size() == 1);
      if (values.size() != 1) continue;
      CHECK(values[0]->text == "0Xff");
    } else if (test.name == "multiline-quotes") {
      const auto values = nodes<StringLit>(result);
      CHECK(values.size() == 1);
      if (values.size() != 1) continue;
      CHECK(values[0]->multiline);
      CHECK(values[0]->text.ends_with("\"\"\"\""));
    } else if (test.name == "multiple-u" || test.name == "octal-escape" ||
               test.name == "string-escape") {
      CHECK(nodes<CharLit>(result).size() == 1);
      CHECK(nodes<StringLit>(result).size() == 1);
    } else if (test.name == "interpolation" ||
               test.name == "custom-interpolation" ||
               test.name == "interpolation-multiline" ||
               test.name == "interpolation-multiple" ||
               test.name == "interpolation-block") {
      const auto values = nodes<InterpolatedString>(result);
      CHECK(values.size() == 1);
      if (values.size() != 1) continue;
      CHECK(values[0]->prefix ==
            (test.name == "custom-interpolation" ? "raw" : "s"));
      CHECK(values[0]->multiline == (test.name == "interpolation-multiline"));
      std::size_t holes = 0;
      bool first = false, second = false, thisRef = false, block = false;
      for (const auto* part : values[0]->parts) {
        if (part->expression) {
          ++holes;
          block |= cursiv::ast_cast<Block>(part->expression) != nullptr;
          if (const auto* path = cursiv::ast_cast<PathExpr>(part->expression))
            if (path->path) {
              first |= path->path->root == "a";
              second |= path->path->root == "b";
              thisRef |= path->path->hasThis;
            }
        }
      }
      CHECK(holes == (test.name == "interpolation-multiple" ? 3u
                      : test.name == "custom-interpolation" ||
                              test.name == "interpolation-block"
                          ? 1u
                          : 2u));
      if (test.name == "interpolation-multiple") {
        CHECK(first);
        CHECK(second);
        CHECK(thisRef);
      }
      if (test.name == "interpolation-block") CHECK(block);
    } else if (test.name == "empty-lambda") {
      const auto values = nodes<Lambda>(result);
      CHECK(values.size() == 2);
      for (const auto* value : values) {
        CHECK(value->params.empty());
        CHECK(value->body);
      }
    } else if (test.name == "interpolation-trivia") {
      const auto values = nodes<InterpolatedString>(result);
      CHECK(values.size() == 2);
      bool leading = false, trailing = false, suffix = false;
      for (const auto* value : values)
        for (const auto* part : value->parts) {
          leading |= part->text == " leading ";
          trailing |= part->text == " tail ";
          suffix |= part->text == " suffix ";
        }
      CHECK(leading);
      CHECK(trailing);
      CHECK(suffix);
    } else if (test.name == "multiline-trailing-commas") {
      const auto values = nodes<DefDef>(result);
      CHECK(values.size() == 1);
      if (values.size() != 1) continue;
      CHECK(values[0]->typeParams.size() == 1);
      CHECK(values[0]->paramClauses.size() == 1);
      if (values[0]->paramClauses.size() != 1) continue;
      CHECK(values[0]->paramClauses[0]->params.size() == 1);
    } else if (test.name == "unicode-arrows") {
      bool byName = false;
      for (const auto* p : nodes<ParamType>(result)) byName |= p->byName;
      CHECK(nodes<Lambda>(result).size() == 1);
      CHECK(nodes<Generator>(result).size() == 1);
      CHECK(nodes<FunctionType>(result).size() == 1);
      CHECK(byName);
    } else if (test.name == "interpolation-pattern") {
      const auto values = nodes<InterpolatedPattern>(result);
      CHECK(values.size() == 1);
      if (values.size() != 1) continue;
      CHECK(values[0]->prefix == "s");
      std::size_t holes = 0;
      for (const auto* part : values[0]->parts)
        holes += part->pattern != nullptr;
      CHECK(holes == 2);
    }
  }
}
}  // namespace scala_audit
