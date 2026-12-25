#pragma once

#include <string_view>

#include "clu/ast.hpp"
#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"

namespace clu_representation_cases {

inline void run(const cursiv::Parser& parser) {
  for (const bool represented : {false, true}) {
    const std::string_view source =
        represented
            ? "utility = cluster is ping before = int rep = int after = bool "
              "own n: int := 1 ping = proc () end ping end utility"
            : "utility = cluster is ping before = int own n: int := 1 ping = "
              "proc () end ping end utility";
    const auto result = cursiv::test::expectCleanParse(parser, source);
    const auto* module = cursiv::ast_cast<clu::ast::Module>(result.value);
    const auto* cluster =
        module ? cursiv::ast_cast<clu::ast::Cluster>(module->routines[0])
               : nullptr;

    REQUIRE(cluster);
    CHECK(cluster->name == "utility");
    CHECK(cluster->parent == module);
    REQUIRE(cluster->isNames.size() == 1);
    CHECK(cluster->isNames[0] == "ping");
    REQUIRE(cluster->preRepEquates.size() == 1);
    CHECK(cluster->preRepEquates[0]->name == "before");
    CHECK(cluster->preRepEquates[0]->parent == cluster);
    REQUIRE(cluster->postRepEquates.size() == (represented ? 1u : 0u));
    REQUIRE(cluster->ownVars.size() == 1);
    CHECK(cluster->ownVars[0]->parent == cluster);
    REQUIRE(cluster->routines.size() == 1);
    CHECK(cluster->routines[0]->name == "ping");
    CHECK(cluster->routines[0]->parent == cluster);
    CHECK(cluster->endName == "utility");
    const auto* rep = cursiv::ast_cast<clu::ast::BuiltinTypeSpec>(cluster->rep);
    CHECK(!(represented ? !rep || rep->kind != clu::ast::Builtin::int_ ||
                              rep->parent != cluster ||
                              cluster->postRepEquates[0]->name != "after" ||
                              cluster->postRepEquates[0]->parent != cluster
                        : cluster->rep != nullptr));
  }
  for (const std::string_view source :
       {"utility = cluster is ping rep int ping = proc () end ping end utility",
        "utility = cluster is ping rep = ping = proc () end ping end utility",
        "utility = cluster is ping ping = proc () end ping rep = int end "
        "utility",
        "utility = cluster is ping end utility",
        "utility = cluster is ping rep = int end utility"}) {
    const auto result = parser.parse(source, cursiv::kNoCancel);
    CHECK(!result.accepted || result.cst().recovered() ||
          !result.diagnostics.empty());
  }
}

}  // namespace clu_representation_cases
