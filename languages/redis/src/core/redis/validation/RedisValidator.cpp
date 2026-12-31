#include "redis/validation/RedisValidator.hpp"

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <memory>

#include "cursiv/validation/ValidationRegistry.hpp"
#include "redis/Argument.hpp"
#include "redis/CoreServices.hpp"
#include "redis/validation/CommandSpecs.hpp"
namespace redis {
namespace {
std::string upper(std::string s) {
  for (char& c : s)
    if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
  return s;
}
const CommandSpec* command(std::string_view name) {
  const auto* end = std::end(commandSpecs);
  const auto* p =
      std::lower_bound(std::begin(commandSpecs), end, name,
                       [](const auto& c, auto n) { return c.name < n; });
  return p != end && p->name == name ? p : nullptr;
}
bool integer(std::string_view s, bool positive) {
  if (s == "0") return !positive;
  const auto start = s.starts_with('-') ? 1u : 0u;
  if (positive && start) return false;
  if (start >= s.size() || s[start] < '1' || s[start] > '9') return false;
  std::int64_t value;
  const auto r = std::from_chars(s.data(), s.data() + s.size(), value);
  return r.ec == std::errc{} && r.ptr == s.data() + s.size();
}
}  // namespace
void RedisValidator::checkArgument(const ast::Argument& v,
                                   cursiv::ValidationAcceptor& a) const {
  if (v.raw.find_first_of("\"'") != v.raw.npos && !argument_value(v).closed)
    a.error(v, "The quoted argument requires a closing quote.")
        .code("redis.quote");
}
void RedisValidator::checkCommand(const ast::Command& c,
                                  cursiv::ValidationAcceptor& a) const {
  if (!c.name) return;
  const auto name = upper(argument_value(*c.name).text);
  const auto* spec = command(name);
  if (!spec || name.find(' ') != name.npos) {
    a.error(*c.name, "Unknown Redis command.").code("redis.command");
    return;
  }
  if (spec->container && !c.arguments.empty()) {
    const auto* sub =
        command(name + " " + upper(argument_value(*c.arguments[0]).text));
    if (!sub) {
      a.error(*c.arguments[0], "Unknown Redis subcommand.")
          .code("redis.command");
      return;
    }
    spec = sub;
  }
  const auto count = c.arguments.size() + 1;
  if ((spec->arity > 0 && count != static_cast<std::size_t>(spec->arity)) ||
      (spec->arity < 0 && count < static_cast<std::size_t>(-spec->arity))) {
    a.error(c, "Wrong number of arguments for this Redis command.")
        .code("redis.arity");
    return;
  }
  if ((name == "MSET" || name == "MSETNX") && c.arguments.size() % 2) {
    a.error(c, "MSET requires key/value pairs.").code("redis.arity");
    return;
  }
  if ((name == "HSET" || name == "HMSET") && c.arguments.size() % 2 == 0) {
    a.error(c, "HSET requires field/value pairs after the key.")
        .code("redis.arity");
    return;
  }
  const auto checkInteger = [&](std::size_t i, bool positive = false) {
    if (!integer(argument_value(*c.arguments[i]).text, positive))
      a.error(*c.arguments[i], positive
                                   ? "Expected a positive 64-bit integer."
                                   : "Expected a canonical signed 64-bit integer.")
          .code("redis.integer");
  };
  const auto badOption = [&](std::size_t i) {
    a.error(*c.arguments[i], "Invalid or incompatible command option.")
        .code("redis.option");
  };
  if (name == "INCRBY" || name == "DECRBY")
    checkInteger(1);
  else if (name == "GETRANGE" || name == "SUBSTR") {
    checkInteger(1);
    checkInteger(2);
  } else if (name == "HINCRBY")
    checkInteger(2);
  else if (name == "SETEX" || name == "PSETEX")
    checkInteger(1, true);
  else if (name == "EXPIRE" || name == "EXPIREAT" || name == "PEXPIRE" ||
           name == "PEXPIREAT") {
    checkInteger(1);
    bool nx = false, xx = false, gt = false, lt = false;
    for (std::size_t i = 2; i < c.arguments.size(); ++i) {
      const auto option = upper(argument_value(*c.arguments[i]).text);
      if (option == "NX") nx = true;
      else if (option == "XX") xx = true;
      else if (option == "GT") gt = true;
      else if (option == "LT") lt = true;
      else return badOption(i);
      if ((nx && (xx || gt || lt)) || (gt && lt)) return badOption(i);
    }
  } else if (name == "SET" || name == "GETEX") {
    const bool set = name == "SET";
    std::string condition, expiry;
    for (std::size_t i = set ? 2 : 1; i < c.arguments.size(); ++i) {
      const auto option = upper(argument_value(*c.arguments[i]).text);
      if (set && option == "GET") continue;
      if (set && (option == "NX" || option == "XX")) {
        if (!condition.empty() && condition != option) return badOption(i);
        condition = option;
        continue;
      }
      if (!expiry.empty() && expiry != option) return badOption(i);
      expiry = option;
      if (option == (set ? "KEEPTTL" : "PERSIST")) continue;
      if ((option != "EX" && option != "PX" && option != "EXAT" &&
           option != "PXAT") || i + 1 == c.arguments.size())
        return badOption(i);
      checkInteger(++i, true);
    }
  }
}
void register_validation_checks(RedisCoreServices& services) {
  using V = RedisValidator;
  services.validator = std::make_unique<const V>(services);
  services.validationRegistry
      ->registerChecks<&V::checkArgument, &V::checkCommand>(
          *services.validator);
}
}  // namespace redis
