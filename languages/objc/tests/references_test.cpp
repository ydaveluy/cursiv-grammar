// How a `goto` links to its label, and what the editor makes of that link.

#include <string>
#include <string_view>

#include "cursiv/Check.hpp"
#include "cursiv/ExpectDiagnosticOptions.hpp"
#include "cursiv/ExpectedCompletion.hpp"
#include "cursiv/ExpectedFindReferences.hpp"
#include "cursiv/ExpectedGoToDefinition.hpp"
#include "cursiv/ExpectedRename.hpp"
#include "cursiv/TestWorkspace.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/services/LspLanguage.hpp"
#include "cursiv/utils/Cancellation.hpp"
#include "objc/LspModule.hpp"

namespace {

namespace ct = cursiv::test;

struct World {
  cursiv::CoreLanguage<objc::ObjcServices, objc::ObjcSharedServices> language =
      cursiv::createLspLanguage<objc::ObjcServices, objc::ObjcSharedServices,
                                objc::install_core_module,
                                objc::install_lsp_module>();
  const objc::ObjcServices& services = language.language;
  const objc::ObjcSharedServices& shared = *language.shared;
};

std::string unresolved(std::string_view name) {
  return "Could not resolve reference to Label named '" + std::string(name) +
         "'.";
}

void a_goto_sees_the_labels_of_its_function() {
  const World world;
  // In a `case`, after another label, in an inner or a sibling block.
  for (const char* const text : {
           "void f(int a) { switch (a) { case 1: goto x; case 2: <|x|>: ; } "
           "goto <|>x; }",
           "void f(void) { goto <|>x; y: <|x|>: ; }",
           "void f(void) { void *p = &&<|>x; <|x|>: ; }",
           "void f(int a) { if (a) goto <|>x; if (a) { <|x|>: ; } }",
           "void f(int a) { while (a) { <|x|>: a--; } if (a) { goto <|>x; } }",
           "- (void)m { goto <|>x; { <|x|>: ; } }",
           "void f(void) { ^{ goto <|>x; { <|x|>: ; } }(); }",
           // A `__label__` keeps its label in the block that declares it.
           "void f(void) { { __label__ x; goto x; x: ; } "
           "{ __label__ x; goto <|>x; { <|x|>: ; } } }",
           // An ordinary `x` does not keep the label in its block.
           "void f(void) { { T x; <|x|>: ; } goto <|>x; }",
           // Labels outside any function.
           "int a = ({ __label__ x; goto <|>x; <|x|>: 1; });",
           "__typeof__(({ __label__ x; goto <|>x; <|x|>: 1; })) b;",
           "struct s { int a[sizeof(({ __label__ x; goto <|>x; <|x|>: 1; }))]; "
           "};",
           "enum e { E = sizeof(({ __label__ x; goto <|>x; <|x|>: 1; })) };",
       }) {
    std::string source = text;
    if (source.starts_with('-'))
      source = "@implementation C\n" + source + "\n@end";
    ct::expectGoToDefinition(world.services, {.text = source});
  }
}

void a_label_out_of_reach_is_unknown() {
  const World world;
  for (const char* const text : {
           "void f(void) { goto x; }",
           "void f(void) { x: ; } void g(void) { goto x; }",
           "@implementation C\n- (void)a { x: ; }\n- (void)b { goto x; }\n@end",
           // A block literal does not see the labels around it.
           "void f(void) { ^{ goto x; }(); x: ; }",
           "void f(void) { x: ^{ ^{ goto x; }(); }(); }",
           "void f(void) { __label__ x; x: ^{ goto x; }(); }",
           "void f(void) { ^{ x: ; }(); goto x; }",
           "void f(void) { { __label__ x; x: ; } goto x; }",
       }) {
    const auto result = ct::validationHelper(world.services, text);
    ct::expectError(result, unresolved("x"));
    CHECK(result.diagnostics.size() == 1);
  }
}

void references_and_rename_stay_in_the_function() {
  const World world;
  ct::expectFindReferences(
      world.services,
      {.text = "void f(int a) { <|<|>end|>: ; if (a) { goto <|end|>; } } "
               "void g(void) { end: goto end; }",
       .includeDeclaration = true});
  ct::expectRename(world.services,
                   {.text = "void f(void) { { <|end|>: ; } goto <|<|>end|>; } "
                            "void g(void) { end: goto end; }",
                    .newName = "done"});
  ct::expectRename(world.services,
                   {.text = "void f(int n) { void *p = &&<|out|>; if (n) goto "
                            "<|out|>; <|o<|>ut|>: n++; }",
                    .newName = "end"});
}

void completion_offers_the_labels_in_reach() {
  const World world;
  ct::TestWorkspace files(world.shared);
  files.parse({{"file:///other.m", "void o(void) { elsewhere: ; }"}},
              cursiv::kNoCancel, {.validation = true});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "void f(void) { goto <|>x; y: { z: ; } ^{ b: ; }(); } "
                  "void g(void) { other: ; }",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "y"));
            CHECK(ct::offers(list, "z"));
            for (const char* const name : {"b", "other", "elsewhere"})
              CHECK(!ct::offers(list, name));
          }});
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "void f(void) { out: ^{ in: goto <|>x; }(); }",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(ct::offers(list, "in"));
            CHECK(!ct::offers(list, "out"));
          }});
  // A label whose name is missing is not offered.
  ct::expectCompletion(
      world.services,
      ct::ExpectedCompletionCallback{
          .text = "void f(int n) {\n  goto <|>;\n  : n++;\n  { : ; }\n}\n",
          .assertion = [](const cursiv::lsp::CompletionList& list) {
            CHECK(!ct::offers(list, ""));
          }});
}

}  // namespace

int main() {
  ct::countExpectations();
  a_goto_sees_the_labels_of_its_function();
  a_label_out_of_reach_is_unknown();
  references_and_rename_stay_in_the_function();
  completion_offers_the_labels_in_reach();
  return ct::report("objc_references_test");
}
