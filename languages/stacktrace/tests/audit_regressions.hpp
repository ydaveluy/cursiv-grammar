#pragma once
#include <string>
#include <variant>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "stacktrace/ast.hpp"
#include "stacktrace/generated/Stacktrace/Module.hpp"

namespace audit_regressions {
inline void run() {
  auto parser = stacktrace::generated::Stacktrace::createParser();
  {
    const auto result = cursiv::test::expectCleanParse(
        *parser,
        "java.lang.IllegalArgumentException: first line\ncontinuation line\n"
        "\nat startup\n... no further details\nCaused by: network is "
        "unavailable\n"
        "\tat Demo.main(Demo.java:1)\n"
        "Caused by: java.io.IOException: inner failure\nmore details\n");
    const auto* root = result.valueAs<stacktrace::ast::StackTrace>();

    REQUIRE(root);
    REQUIRE(root->messages.size() == 1);
    REQUIRE(root->frames.size() == 1);
    REQUIRE(root->sections.size() == 1);
    REQUIRE(root->sections[0]->message);
    CHECK(root->messages[0]->message ==
          "first line\ncontinuation line\n\nat startup\n"
          "... no further details\nCaused by: network is unavailable");
    CHECK(root->sections[0]->message->message == "inner failure\nmore details");
  }
  for (const auto* origin : {"space loader//", "space loader/mod.name@1.0/"}) {
    const std::string source =
        std::string("java.lang.RuntimeException: message\n\tat ") + origin +
        "demo.Main.run(Main.java:9)\n";
    const auto result = cursiv::test::expectCleanParse(*parser, source);
    const auto* root = result.valueAs<stacktrace::ast::StackTrace>();

    REQUIRE(root);
    REQUIRE(root->frames.size() == 1);
    const auto* frame = std::get_if<stacktrace::ast::AtLine*>(&root->frames[0]);
    REQUIRE(frame);
    CHECK((*frame)->origin == origin);
    CHECK((*frame)->className == "demo.Main");
    CHECK((*frame)->method == "run");
    CHECK((*frame)->line == 9);
  }
  struct Case {
    const char* file;
    const char* thread;
    const char* exception;
    const char* message;
    const char* origin;
    const char* className;
    const char* method;
    const char* sourceFile;
    std::int64_t line;
    std::size_t sections;
  };
  const Case cases[] = {
      {"00.stacktrace", nullptr, "java.lang.RuntimeException",
       "échec: bad value!", nullptr, "demo.Main", "run", "Main.java", 42, 0},
      {"01.stacktrace", nullptr, "java.lang.RuntimeException",
       "échec: bad value!", nullptr, "demo.Main$Worker", "<init>", "Main.java",
       0, 0},
      {"02.stacktrace", nullptr, "java.lang.RuntimeException",
       "échec: bad value!", nullptr, "demo.Kotlin", "λ$work", "Foo.kt", 99, 0},
      {"03.stacktrace", nullptr, "java.lang.RuntimeException",
       "échec: bad value!", nullptr, "演示.主类", "调用", "源.java", 18, 0},
      {"04.stacktrace", nullptr, "java.lang.RuntimeException",
       "échec: bad value!", "java.base/", "java.lang.Thread", "run",
       "Thread.java", 833, 0},
      {"05.stacktrace", nullptr, "java.lang.RuntimeException",
       "échec: bad value!", "org.demo.lib@2.1-beta/", "demo.Main", "run",
       "Main.java", 9, 0},
      {"06.stacktrace", nullptr, "java.lang.RuntimeException",
       "échec: bad value!", "loader//", "demo.Main", "run", "Unknown Source",
       -1, 0},
      {"07.stacktrace", nullptr, "java.lang.RuntimeException",
       "échec: bad value!", "demo.loader/org.demo.lib@2.1/", "demo.Main", "run",
       "Main.scala", -1, 0},
      {"08.stacktrace", nullptr, "java.lang.RuntimeException",
       "échec: bad value!", nullptr, "demo.Native", "call", "Native Method", -1,
       0},
      {"09.stacktrace", nullptr, "java.lang.RuntimeException",
       "échec: bad value!", nullptr, "demo.Init", "<clinit>", "Main.groovy", 12,
       0},
      {"10.stacktrace", nullptr, "java.lang.RuntimeException",
       "  padded message", nullptr, "demo.Init", "<clinit>", "Main.groovy", 12,
       0},
      {"11.stacktrace", nullptr, "java.lang.RuntimeException", "", nullptr,
       "demo.Init", "<clinit>", "Main.groovy", 12, 0},
      {"12.stacktrace", nullptr, "java.lang.RuntimeException", nullptr, nullptr,
       "demo.Init", "<clinit>", "Main.groovy", 12, 0},
      {"13.stacktrace", nullptr, "java.lang.RuntimeException",
       "échec: bad value!", nullptr, "demo.Init", "<clinit>", "Main.groovy", 12,
       3},
      {"14.stacktrace", nullptr, "java.lang.RuntimeException",
       "échec: bad value!", nullptr, "demo.Init", "<clinit>", "Main.groovy", 12,
       2},
      {"15.stacktrace", "worker", "java.lang.RuntimeException",
       "échec: bad value!", nullptr, "demo.Init", "<clinit>", "Main.groovy", 12,
       0},
  };
  const auto equal = [](const auto& value, const char* expected) {
    return expected ? value && *value == expected : !value;
  };
  for (const auto& test : cases) {
    const std::string source = cursiv::test::readFile(
        std::string(CURSIV_TEST_DIR) + "/native/" + test.file);
    const auto result = cursiv::test::expectCleanParse(*parser, source);
    const auto* root =
        cursiv::ast_cast<stacktrace::ast::StackTrace>(result.value);

    REQUIRE(root);
    REQUIRE(!root->parent);
    REQUIRE(root->messages.size() == 1);
    REQUIRE(root->frames.size() == 1);
    REQUIRE(root->sections.size() == test.sections);
    const auto* message = root->messages[0];
    const auto* frame = std::get_if<stacktrace::ast::AtLine*>(&root->frames[0]);
    CHECK(message->parent == root);
    CHECK(message->className == test.exception);
    REQUIRE(equal(message->thread, test.thread));
    REQUIRE(equal(message->message, test.message));
    REQUIRE(frame);
    CHECK((*frame)->parent == root);
    REQUIRE(equal((*frame)->indentation, "\t"));
    REQUIRE(equal((*frame)->origin, test.origin));
    CHECK((*frame)->className == test.className);
    REQUIRE(equal((*frame)->method, test.method));
    CHECK((*frame)->file == test.sourceFile);
    REQUIRE(!(test.line < 0 ? (*frame)->line.has_value()
                            : !(*frame)->line || *(*frame)->line != test.line));
    if (test.sections == 3) {
      const auto* suppressed = root->sections[0];
      const auto* nestedCause = root->sections[1];
      const auto* outerCause = root->sections[2];
      CHECK(suppressed->parent == root);
      CHECK(suppressed->caption == "Suppressed:");
      REQUIRE(equal(suppressed->indentation, "\t"));
      REQUIRE(suppressed->message);
      CHECK(suppressed->message->parent == suppressed);
      REQUIRE(equal(suppressed->message->message, "close failed"));
      REQUIRE(suppressed->frames.size() == 2);
      CHECK(nestedCause->caption == "Caused by:");
      REQUIRE(equal(nestedCause->indentation, "\t"));
      REQUIRE(nestedCause->frames.size() == 1);
      CHECK(outerCause->caption == "Caused by:");
      REQUIRE(!outerCause->indentation);
      REQUIRE(outerCause->frames.size() == 2);
      const auto* shared =
          std::get_if<stacktrace::ast::EllipsisLine*>(&suppressed->frames[1]);
      const auto* allShared =
          std::get_if<stacktrace::ast::EllipsisLine*>(&nestedCause->frames[0]);
      REQUIRE(shared);
      CHECK((*shared)->more == 1);
      REQUIRE(equal((*shared)->indentation, "\t\t"));
      REQUIRE(allShared);
      CHECK((*allShared)->more == 2);
      CHECK((*allShared)->parent == nestedCause);
    }
    if (test.sections == 2) {
      const auto* cycle = root->sections[1];
      CHECK(cycle->parent == root);
      CHECK(cycle->caption == "Caused by:");
      REQUIRE(!cycle->message);
      REQUIRE(equal(cycle->circularReference,
                    "java.lang.RuntimeException: échec: bad value!"));
      CHECK(cycle->frames.empty());
    }
  }
}
}  // namespace audit_regressions
