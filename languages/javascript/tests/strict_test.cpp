// Strict mode is judged after the parse: the eight strict-mode-gated words
// are names everywhere to the grammar, and the validator refuses them where
// the code is strict -- a prologue, a class body, a module.

#include <string>
#include <string_view>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "cursiv/services/SharedCoreServices.hpp"
#include "cursiv/validation/Diagnostic.hpp"
#include "cursiv/workspace/Document.hpp"
#include "cursiv/workspace/DocumentBuilder.hpp"
#include "cursiv/workspace/DocumentFactory.hpp"
#include "cursiv/workspace/Documents.hpp"
#include "javascript/CoreServices.hpp"

namespace {

// The error diagnostics a document ends the build with: the parse's and the
// validator's alike.
std::size_t errors(std::string_view text) {
  static const auto language =
      cursiv::createLanguage<javascript::JavaScriptCoreServices,
                             javascript::JavaScriptSharedCoreServices,
                             javascript::install_core_module>();
  static unsigned n = 0;
  auto document = language.shared->documentFactory->fromString(
      std::string(text), "file:///strict" + std::to_string(n++) + ".js",
      cursiv::kNoCancel);
  cursiv::Document* const raw = document.get();
  language.shared->documents->addDocument(std::move(document));
  cursiv::Document* const set[] = {raw};
  language.shared->documentBuilder->build(set, cursiv::kNoCancel);
  std::size_t count = 0;
  for (const cursiv::Diagnostic& d : raw->diagnostics)
    if (d.severity == cursiv::DiagnosticSeverity::Error) ++count;
  return count;
}

void expect(std::string_view text, std::size_t want) {
  const std::size_t got = errors(text);
  CHECK(got == want);
}

void the_sample_parses() {
  // Sloppy code: the words are names, the octal a number.
  expect("var let = 0;\n", 0);
  expect("let foo = 123;\nvar let = 123;\nvar async = 456;\n", 0);
  expect("function f() { var static = 1; return static; }\n", 0);
  expect("x = 0755;\n", 0);
  expect("var a = 08, b = 09.5;\n", 0);
  // Strict by a prologue, by a function's own prologue, by a class body,
  // by being a module.
  expect("\"use strict\";\nvar let = 0;\n", 1);
  expect("'use strict';\nvar package = 0;\n", 1);
  expect("function f() { \"use strict\"; var static = 1; }\n", 1);
  expect("function f() { \"use strict\"; function g() { var let = 1; } }\n", 1);
  expect("class C { m() { var interface = 1; } }\n", 1);
  expect("import \"m\";\nvar let = 1;\n", 1);
  expect("\"use strict\";\nx = 0755;\n", 1);
  expect("\"use strict\";\nx = 08;\n", 1);
  // A property name is any word, and a sloppy function beside a strict one
  // stays sloppy.
  expect("\"use strict\";\no.let = 1; var p = {static: 2};\n", 0);
  expect("class C { static() {} }\n", 0);
  expect("function s() { \"use strict\"; }\nfunction n() { var let = 0; }\n",
         0);
}

void restricted_targets() {
  expect("var eval; function f(arguments) { eval = arguments; }", 0);
  expect("'use strict'; eval(x); const o = {arguments}; o.eval++;", 0);
  expect("'use strict'; eval: for (;;) break eval;", 0);
  expect("'use strict'; const {eval:x, [arguments]: y = eval} = obj;", 0);
  expect("'use strict'; function f(x = arguments) { this.x = eval; }", 0);
  expect("import {eval as fn, arguments as args} from 'm';", 0);
  expect("import {eval} from 'm';", 1);
  expect("import * as arguments from 'm';", 1);
  expect("function eval() { 'use strict'; }", 1);
  expect("class C { f(arguments) {} }", 1);
  expect("'use strict'; (eval) => 0;", 1);
  expect("'use strict'; try {} catch (arguments) {}", 1);
  expect("export const {k: [x, ...\\u0065val]} = obj;", 1);
  expect("'use strict'; ({arguments = 1} = obj);", 1);
  expect("'use strict'; for (eval of seq) {}", 1);
  expect("'use strict'; for ([arguments] in obj) {}", 1);
  expect("'use strict'; ++eval; arguments--;", 2);
  expect("const let = 1;", 1);
  expect("let {x: let = 0} = obj;", 1);
  expect("var let = 1; const value = let; let++;", 0);
  expect("this = 1; ++this; this--;", 3);
}

void await_contexts() {
  expect("export {}; await task();", 0);
  expect("const fs = await import('fs');", 0);
  expect("async function f(){ for await (const x of xs) {} }", 0);
  expect("function f(){ for await (const x of xs) {} }", 1);
  expect("function f(){ return await task(); }", 1);
  expect("async function f(){ function g(){ await x; } }", 1);
  expect("export {}; function f(){ await(x); }", 1);
  expect("function f(){ return await /*call*/ (x); }", 0);
  expect("function f(){ return await[0] + await - 1; }", 0);
  expect("function f(){ return (await (x)); }", 0);
  expect("function f(){ return (\n  await x\n); }", 1);
  expect("function f(){ await\ng(); }", 0);
  expect("class C { x = await task(); }", 1);
  expect("class C { x = async () => await task(); }", 0);
  expect("function f(x = await g()) {}", 1);
  expect("function* f(x = await g()) {}", 1);
  expect("const f = (x = await g()) => x;", 1);
  expect("async function f(x = await g()) {}", 1);
  expect("async function* f(x = await g()) {}", 1);
  expect("async function f(x = async () => await g()) { await x(); }", 0);
  expect("function f(x = await(1)) {}", 0);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_sample_parses();
  restricted_targets();
  await_contexts();
  return cursiv::test::report("javascript_strict_test");
}
