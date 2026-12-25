// The smoke test of the language: every corpus document parses clean, one is
// read back field by field, and a document of our own exercises obs-fold
// line continuation, which no corpus document uses.

#include <string>

#include "audit_regressions.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "http/CoreServices.hpp"
#include "http/ast.hpp"

namespace {

const char* const kExamples[] = {
    "options.http",
    "ping.http",
    "post.http",
    "trace.http",
};

void the_examples_parse() {
  {
    const auto audit_language =
        cursiv::createLanguage<http::HttpCoreServices,
                               http::HttpSharedCoreServices,
                               http::install_core_module>();
    const auto audit_result = cursiv::test::expectCleanParse(
        *audit_language.language.parser,
        "GET / HTTP/1.1\r\nHost: example.org\r\n\r\npayload");

    const auto* message = audit_result.valueAs<http::ast::Message>();
    REQUIRE(message);
    REQUIRE(message->headersTerminated);
    CHECK(message->body == "payload");
    CHECK(message->headers.size() == 1);
  }

  const auto language = cursiv::createLanguage<http::HttpCoreServices,
                                               http::HttpSharedCoreServices,
                                               http::install_core_module>();
  http_audit::run(*language.language.parser);

  for (const char* const name : kExamples) {
    const std::string path = std::string(CURSIV_EXAMPLE_DIR) + "/" + name;
    const std::string text = cursiv::test::readFile(path);
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text, path);

    const auto* const root = result.valueAs<http::ast::Message>();
    REQUIRE(root != nullptr);

    const auto& message = *root;
    CHECK(message.request_line != nullptr);
  }

  // obs_fold.http: an X-Long header folded over two continuation lines,
  // which no corpus document exercises.
  {
    const std::string text =
        cursiv::test::readFile(std::string(CURSIV_TEST_DIR) + "/obs_fold.http");
    REQUIRE(!text.empty());

    const cursiv::ParseResult result =
        cursiv::test::expectCleanParse(*language.language.parser, text);

    const auto& message = *static_cast<const http::ast::Message*>(result.value);
    REQUIRE(message.headers.size() == 2);
    const auto& folded = *message.headers[1];
    CHECK(folded.name == "X-Long");
    CHECK(folded.value == "first\n second\n\tthird");
  }

  // post.http, read back field by field: the request line and a header.
  const std::string postText =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/post.http");
  const cursiv::ParseResult result =
      language.language.parser->parse(postText, cursiv::kNoCancel);
  const auto& post = *static_cast<const http::ast::Message*>(result.value);

  const auto& line = *post.request_line;
  CHECK(line.method == "POST");
  CHECK(line.version == "1.1");
  CHECK(line.target.substr(0, 4) == "/url");

  bool foundHost = false;
  for (const http::ast::HeaderField* const header : post.headers) {
    if (header->name != "Host") continue;
    foundHost = true;
    CHECK(header->value == "www.google.com.hk");
  }
  REQUIRE(foundHost);

  // options.http: an empty header value ("%%:").
  const std::string optionsText =
      cursiv::test::readFile(std::string(CURSIV_EXAMPLE_DIR) + "/options.http");
  const cursiv::ParseResult optionsResult =
      language.language.parser->parse(optionsText, cursiv::kNoCancel);
  const auto& options =
      *static_cast<const http::ast::Message*>(optionsResult.value);
  REQUIRE(options.headers.size() == 1);
  CHECK(options.headers[0]->value.empty());
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("http_grammar_test");
}
