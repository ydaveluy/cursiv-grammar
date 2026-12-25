#pragma once
#include <array>
#include <string>
#include <utility>
#include <vector>

#include "cursiv/Check.hpp"
#include "cursiv/ParseHelper.hpp"
#include "cursiv/parser/Parser.hpp"
#include "desktopentry/CoreServices.hpp"
namespace audit_regressions {
inline void run(const desktopentry::DesktopEntryCoreServices& services) {
  struct Group {
    std::string name;
    std::vector<std::pair<std::string, std::string>> entries;
  };
  struct Case {
    const char* source;
    std::vector<Group> groups;
  };
  const std::array cases = {
      Case{"[Desktop Entry]\nName=App\nEmpty=\n",
           {Group{"Desktop Entry", {{"Name", "App"}, {"Empty", ""}}}}},
      Case{"[Desktop Entry]\r\n\t\r\n  # ignored=comment\r\n  Name =App\r\n",
           {Group{"Desktop Entry", {{"Name", "App"}}}}},
      Case{"[Équipe]\nNom=bonjour\n", {Group{"Équipe", {{"Nom", "bonjour"}}}}},
      Case{
          "[Desktop Entry]\n123=number\nÉtiquette=oui\nX_Name=under\n",
          {Group{
              "Desktop Entry",
              {{"123", "number"}, {"Étiquette", "oui"}, {"X_Name", "under"}}}}},
      Case{"[Desktop "
           "Entry]\nName[es_419]=Hola\nName[sr_RS.UTF-8@latin]=Zdravo\n",
           {Group{"Desktop Entry",
                  {{"Name[es_419]", "Hola"},
                   {"Name[sr_RS.UTF-8@latin]", "Zdravo"}}}}},
      Case{"[ spaced name ]\nName=  initial and final  \n",
           {Group{" spaced name ", {{"Name", "initial and final  "}}}}},
      Case{"[Desktop Entry]\nMimeType=text/plain;image/png;\nExec=run %F "
           "--url=https://a.test?q=x=y\n",
           {Group{"Desktop Entry",
                  {{"MimeType", "text/plain;image/png;"},
                   {"Exec", "run %F --url=https://a.test?q=x=y"}}}}},
  };
  for (const auto& test : cases) {
    const std::string source(test.source);
    const auto result =
        cursiv::test::expectCleanParse(*services.parser, source);
    const auto* doc = result.valueAs<desktopentry::ast::Document>();

    REQUIRE(doc);
    REQUIRE(doc->groups.size() == test.groups.size());
    for (std::size_t i = 0; i < test.groups.size(); ++i) {
      const auto* group = doc->groups[i];
      const auto& expected = test.groups[i];
      CHECK(group->name == expected.name);
      CHECK(group->parent == doc);
      REQUIRE(group->entries.size() == expected.entries.size());
      for (std::size_t j = 0; j < expected.entries.size(); ++j) {
        const auto* entry = group->entries[j];
        std::string key(entry->key);
        if (entry->locale) {
          const auto* locale = entry->locale;
          CHECK(locale->parent == entry);
          key += '[';
          key += locale->language;
          if (!locale->country.empty()) {
            key += '_';
            key += locale->country;
          }
          if (!locale->encoding.empty()) {
            key += '.';
            key += locale->encoding;
          }
          if (!locale->modifier.empty()) {
            key += '@';
            key += locale->modifier;
          }
          key += ']';
        }
        CHECK(key == expected.entries[j].first);
        CHECK(entry->rawValue == expected.entries[j].second);
        CHECK(entry->parent == group);
      }
    }
  }
}
}  // namespace audit_regressions
