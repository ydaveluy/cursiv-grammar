#include <filesystem>
#include <string>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/ValidationHelper.hpp"
#include "cursiv/ValidationResult.hpp"
#include "cursiv/parser/Parser.hpp"
#include "cursiv/services/CoreLanguage.hpp"
#include "redis/Argument.hpp"
#include "redis/CoreServices.hpp"

namespace {

void the_examples_parse() {
  const auto language = cursiv::createLanguage<redis::RedisCoreServices,
                                               redis::RedisSharedCoreServices,
                                               redis::install_core_module>();
  const auto clean = [&](std::string_view text) {
    const auto r = language.language.parser->parse(text, cursiv::kNoCancel);
    return r.accepted && !r.cst().recovered() && r.diagnostics.empty();
  };
  const char* const valid[] = {
      "GET test",
      "SET test val",
      "SET test val NX EX 60",
      "SET test val XX GET KEEPTTL",
      "DEL a b c",
      "EXISTS a b c",
      "EXPIRE key 10",
      "EXPIRE key 10 NX",
      "EXPIRE key -1 GT",
      "HSET key f1 v1 f2 v2",
      "HRANDFIELD key 3 WITHVALUES",
      "ZADD key GT CH 1 a 2 b",
      "ZADD key NX INCR 1 a",
      "ZRANGEBYSCORE key (5 +inf",
      "ZRANGEBYSCORE key -inf +inf WITHSCORES",
      "ZCOUNT key (1 10",
      "LMOVE a b LEFT RIGHT",
      "LPOS key el RANK 1 COUNT 2 MAXLEN 100",
      "COPY a b DB 1 REPLACE",
      "SCAN 0 MATCH * COUNT 10 TYPE string",
      "SINTERCARD 2 a b LIMIT 5",
      "ZUNIONSTORE dst 2 a b WEIGHTS 1 2 AGGREGATE MAX",
      "RANDOMKEY",
      "WAIT 0 100",
      "GET a\nGET b\n",
      "GET a\nGET b",
      "GET a\n\n\nGET b\n\n",
      "",
      "SET \"my key\" 'my val'",
      "SET \"a\\\"b\" c",
      "get test",
      "Get test",
      "gEt test",
      "set test val nx ex 60"};
  for (auto* s : valid) {
    CHECK(clean(s));
    const auto v = cursiv::test::validationHelper(language.language, s);
    CHECK(v.diagnostics.empty());
  }
  for (const auto text : {"SMOVE a b \"\"", "\"ACL\" \"CAT\"",
                          "EXPIREAT k 10 XX GT", "pexpire k 0 xx lt",
                          "SET k v NX GET PX 1", "SET k v ex \"12\"",
                          "GETEX k PERSIST", "GETEX k EXAT 123",
                          "SETEX k 1 v", "PSETEX k 123 v"}) {
    const auto v = cursiv::test::validationHelper(language.language, text);
    CHECK(v.diagnostics.empty());
  }
  struct Invalid {
    const char* text;
    const char* code;
  };
  for (const auto test : {
           Invalid{"SMOVE a b", "redis.arity"},
           Invalid{"\"ACL CAT\" category", "redis.command"},
           Invalid{"\"CLIENT ID\" arg", "redis.command"},
           Invalid{"EXPIRE key 10 NX GT", "redis.option"},
           Invalid{"EXPIREAT key 10 xx nx", "redis.option"},
           Invalid{"PEXPIRE key 10 GT LT", "redis.option"},
           Invalid{"PEXPIREAT key 10 bad", "redis.option"},
           Invalid{"SET k v NX XX", "redis.option"},
           Invalid{"SET k v EX 1 KEEPTTL", "redis.option"},
           Invalid{"SET k v KEEPTTL PX 2", "redis.option"},
           Invalid{"SET k v EX", "redis.option"},
           Invalid{"SET k v PX 2 EXAT 3", "redis.option"},
           Invalid{"SET k v EX x", "redis.integer"},
           Invalid{"SETEX k 0 v", "redis.integer"},
           Invalid{"PSETEX k -1 v", "redis.integer"},
           Invalid{"GETEX k EX 01", "redis.integer"},
           Invalid{"GETEX k PXAT 0", "redis.integer"},
           Invalid{"GETEX k PERSIST PX 1", "redis.option"},
           Invalid{"GETEX k GET", "redis.option"}}) {
    const auto v = cursiv::test::validationHelper(language.language, test.text);
    CHECK(v.diagnostics.size() == 1 && v.diagnostics[0].code == test.code);
  }
  const char* const runtimeInvalid[] = {"GET",
                                        "SET a",
                                        "NOTACOMMAND a b",
                                        "GET a b",
                                        "EXPIRE key",
                                        "SET \"unterminated",
                                        "GET a\nNOTACOMMAND b",
                                        "GET a GET b"};
  for (auto* s : runtimeInvalid) {
    CHECK(clean(s));
    const auto v = cursiv::test::validationHelper(language.language, s);
    CHECK(!v.diagnostics.empty());
  }
  for (auto* s : {"get test", "Get test", "gEt test", "set test val nx ex 60",
                  "ZADD z 1.5 a"})
    CHECK(clean(s));
  const auto check = [&](std::string_view source,
                         std::initializer_list<std::string_view> expected) {
    const auto r =
        cursiv::test::expectCleanParse(*language.language.parser, source);

    auto* d = cursiv::ast_cast<redis::ast::Document>(r.value);
    REQUIRE(d && d->commands.size() == 1);
    auto* c = d->commands[0];
    CHECK(c->arguments.size() + 1 == expected.size());
    std::size_t i = 0;
    for (auto want : expected) {
      const auto* v = i ? c->arguments[i - 1] : c->name;
      CHECK(v && redis::argument_value(*v).text == want);
      ++i;
    }
  };
  check("SET NX XX", {"SET", "NX", "XX"});
  check("\vSET a b", {"SET", "a", "b"});
  check("\fSET a b", {"SET", "a", "b"});
  check("SET \v\fa b", {"SET", "a", "b"});
  check("SET a b\vc", {"SET", "a", "b\vc"});
  check("SET a b\fc", {"SET", "a", "b\fc"});
  check("SET a \"b\"\v\fc", {"SET", "a", "b", "c"});
  {
    const auto whitespace =
        cursiv::test::expectCleanParse(*language.language.parser, "\v\f");
    const auto* document = whitespace.valueAs<redis::ast::Document>();

    CHECK(document && document->commands.empty());
  }
  check("SET mykey myval NX GET EX 60",
        {"SET", "mykey", "myval", "NX", "GET", "EX", "60"});
  check("EXPIRE key -1 GT", {"EXPIRE", "key", "-1", "GT"});
  check("HEXPIRE h 100 NX FIELDS 2 f1 f2",
        {"HEXPIRE", "h", "100", "NX", "FIELDS", "2", "f1", "f2"});
  check("ZCOUNT key (5 +inf", {"ZCOUNT", "key", "(5", "+inf"});
  check("SET \"my key\" \"a\\\"b\"", {"SET", "my key", "a\"b"});
  check("SCAN 0 MATCH * COUNT 1 TYPE string",
        {"SCAN", "0", "MATCH", "*", "COUNT", "1", "TYPE", "string"});
  const std::string multi = "SET a 1\nGET a\nDEL a\n";
  const auto result = language.language.parser->parse(multi, cursiv::kNoCancel);
  auto* d = cursiv::ast_cast<redis::ast::Document>(result.value);
  CHECK(d && d->commands.size() == 3);
  if (d && d->commands.size() == 3) {
    CHECK(redis::argument_value(*d->commands[0]->name).text == "SET");
    CHECK(redis::argument_value(*d->commands[1]->name).text == "GET");
    CHECK(redis::argument_value(*d->commands[2]->name).text == "DEL");
  }
  unsigned files = 0;
  for (const auto& e : std::filesystem::directory_iterator(
           std::string(CURSIV_EXAMPLE_DIR) + "/example"))
    if (e.path().extension() == ".redis") {
      const auto source = cursiv::test::readFile(e.path().string());
      CHECK(clean(source));
      ++files;
    }
  CHECK(files == 60);
}

}  // namespace

int main() {
  cursiv::test::countExpectations();
  the_examples_parse();
  return cursiv::test::report("redis_grammar_test");
}
