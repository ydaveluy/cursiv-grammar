#pragma once
#include <string>
#include <vector>

#include "cursiv/utils/JsonValue.hpp"
#include "gff3/Value.hpp"
#include "gff3/ast.hpp"
using J = cursiv::JsonValue;
inline std::string unquote(std::string_view raw) {
  const auto decoded = gff3::attribute_value(raw);
  return decoded ? *decoded : std::string(raw);
}
inline J coordinate(std::string_view raw) {
  if (raw.empty() || raw == ".") return nullptr;
  bool negative = raw.front() == '-';
  if (negative || raw.front() == '+') raw.remove_prefix(1);
  auto i = raw.find_first_not_of('0');
  if (i == raw.npos) return "0";
  return (negative ? "-" : "") + std::string(raw.substr(i));
}
// The values of an attribute as written.
inline std::vector<std::string_view> raw_values(const gff3::ast::Attribute& a) {
  std::vector<std::string_view> raws;
  if (const auto* id = cursiv::ast_cast<gff3::ast::FeatureId>(&a);
      id && a.hasEquals)
    raws.push_back(id->name);
  raws.insert(raws.end(), a.values.begin(), a.values.end());
  for (const auto& parent : a.parents) raws.push_back(parent.refText);
  return raws;
}
inline J feature_view(const gff3::ast::Feature& f) {
  J::Object attributes;
  if (f.attributesMissing) attributes["."] = J::Array{};
  for (auto* a : f.attributes) {
    auto& values = attributes[a->key];
    if (!values.isArray()) values = J::Array{};
    const auto raws = raw_values(*a);
    if (!(raws.size() == 1 && raws[0].empty()))
      for (auto raw : raws) values.array().emplace_back(unquote(raw));
  }
  J::Array extra;
  for (auto x : f.extra) extra.emplace_back(x);
  return J::Object{{"seqid", f.seqid},
                   {"source", f.source},
                   {"type", f.type},
                   {"start", coordinate(f.start)},
                   {"end", coordinate(f.end)},
                   {"score", f.score},
                   {"strand", f.strand},
                   {"phase", f.phase},
                   {"attributes", std::move(attributes)},
                   {"extra", std::move(extra)}};
}
inline J features_view(const gff3::ast::Document& doc) {
  J::Array fs;
  for (const auto& line : doc.lines) {
    if (const auto* f = std::get_if<gff3::ast::Feature*>(&line); f && *f)
      fs.push_back(feature_view(**f));
  }
  return fs;
}

inline J fasta_view(const gff3::ast::Document& doc) {
  J::Array sequences;
  if (doc.fasta)
    for (auto* s : doc.fasta->sequences) {
      std::string bases;
      for (auto line : s->lines) bases += line;
      sequences.emplace_back(
          J::Object{{"name", s->name}, {"sequence", std::move(bases)}});
    }
  return sequences;
}

inline J directives_view(const gff3::ast::Document& doc) {
  J::Array ds;
  for (const auto& line : doc.lines) {
    if (auto* c = std::get_if<gff3::ast::CommentLine*>(&line);
        c && *c && (*c)->text.starts_with("##"))
      ds.emplace_back((*c)->text.substr(2));
  }
  return ds;
}

inline J document_view(const gff3::ast::Document& doc) {
  return J::Object{{"features", features_view(doc)},
                   {"directives", directives_view(doc)},
                   {"fasta", fasta_view(doc)}};
}
