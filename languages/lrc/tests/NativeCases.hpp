#pragma once
#include <string_view>
struct NativeCase {
  std::string_view name, file, native, error;
  bool readerDifference;
};
inline constexpr NativeCase nativeCases[]{
    {"ordinary", "ordinary.lrc",
     "{\"lyrics\":[{\"milliseconds\":12000,\"text\":\"Line "
     "1\"},{\"milliseconds\":17200,\"text\":\"Line "
     "2\"}],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":\"\","
     "\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "", false},
    {"no-fraction", "no-fraction.lrc",
     "{\"lyrics\":[{\"milliseconds\":12000,\"text\":\"Text\"}],\"metadata\":{"
     "\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":\"\","
     "\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":\"\"},"
     "\"offset\":0}",
     "", false},
    {"one-digit", "one-digit.lrc",
     "{\"lyrics\":[{\"milliseconds\":1500,\"text\":\"Half\"}],\"metadata\":{"
     "\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":\"\","
     "\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":\"\"},"
     "\"offset\":0}",
     "", false},
    {"three-digits", "three-digits.lrc",
     "{\"lyrics\":[{\"milliseconds\":1125,\"text\":\"Millisecond\"}],"
     "\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":"
     "\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":"
     "\"\"},\"offset\":0}",
     "", false},
    {"six-digits", "six-digits.lrc",
     "{\"lyrics\":[{\"milliseconds\":1123,\"text\":\"Microseconds\"}],"
     "\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":"
     "\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":"
     "\"\"},\"offset\":0}",
     "", false},
    {"empty-lyric", "empty-lyric.lrc",
     "{\"lyrics\":[{\"milliseconds\":12000,\"text\":\"\"}],\"metadata\":{"
     "\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":\"\","
     "\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":\"\"},"
     "\"offset\":0}",
     "", false},
    {"multiple", "multiple.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"Repeat\"},{"
     "\"milliseconds\":3500,\"text\":\"Repeat\"}],\"metadata\":{\"album\":\"\","
     "\"artist\":\"\",\"author\":\"\",\"editor\":\"\",\"length\":\"\",\"lrc_"
     "creator\":\"\",\"title\":\"\",\"version\":\"\"},\"offset\":0}",
     "", false},
    {"out-of-order", "out-of-order.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"A\"},{\"milliseconds\":"
     "3000,\"text\":\"B\"}],\"metadata\":{\"album\":\"\",\"artist\":\"\","
     "\"author\":\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\","
     "\"title\":\"\",\"version\":\"\"},\"offset\":0}",
     "", false},
    {"metadata", "metadata.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"Text\"}],\"metadata\":{"
     "\"album\":\"Album\",\"artist\":\"Artist\",\"author\":\"Author\","
     "\"editor\":\"Editor\",\"length\":\"03:20\",\"lrc_creator\":\"Creator\","
     "\"title\":\"Title\",\"version\":\"1.0\"},\"offset\":0}",
     "", false},
    {"unknown", "unknown.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"X\"}],\"metadata\":{"
     "\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":\"\","
     "\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":\"\"},"
     "\"offset\":0}",
     "", false},
    {"offset-positive", "offset-positive.lrc",
     "{\"lyrics\":[{\"milliseconds\":2750,\"text\":\"X\"}],\"metadata\":{"
     "\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":\"\","
     "\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":\"\"},"
     "\"offset\":0}",
     "", false},
    {"offset-negative", "offset-negative.lrc",
     "{\"lyrics\":[{\"milliseconds\":750,\"text\":\"X\"}],\"metadata\":{"
     "\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":\"\","
     "\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":\"\"},"
     "\"offset\":0}",
     "", false},
    {"metadata-spaces", "metadata-spaces.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"  hello  "
     "\"}],\"metadata\":{\"album\":\"\",\"artist\":\"Artist "
     "\",\"author\":\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\","
     "\"title\":\"\",\"version\":\"\"},\"offset\":0}",
     "", false},
    {"unicode", "unicode.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"Ça "
     "va\"}],\"metadata\":{\"album\":\"\",\"artist\":\"Élodie\",\"author\":"
     "\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "", false},
    {"brackets", "brackets.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"a]b [00:02] "
     "literal\"}],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":\"\","
     "\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "", false},
    {"plain", "plain.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"X\"}],\"metadata\":{"
     "\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":\"\","
     "\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":\"\"},"
     "\"offset\":0}",
     "", false},
    {"crlf", "crlf.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"X\"},{\"milliseconds\":"
     "2000,\"text\":\"Y\"}],\"metadata\":{\"album\":\"\",\"artist\":\"\","
     "\"author\":\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\","
     "\"title\":\"\",\"version\":\"\"},\"offset\":0}",
     "", false},
    {"cr", "cr.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"X\"},{\"milliseconds\":"
     "2000,\"text\":\"Y\"}],\"metadata\":{\"album\":\"\",\"artist\":\"\","
     "\"author\":\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\","
     "\"title\":\"\",\"version\":\"\"},\"offset\":0}",
     "", false},
    {"blank-lines", "blank-lines.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"X\"}],\"metadata\":{"
     "\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":\"\","
     "\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":\"\"},"
     "\"offset\":0}",
     "", false},
    {"empty", "empty.lrc",
     "{\"lyrics\":[],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":"
     "\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "", false},
    {"metadata-only", "metadata-only.lrc",
     "{\"lyrics\":[],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":"
     "\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":"
     "\"Title\",\"version\":\"\"},\"offset\":0}",
     "", false},
    {"fraction-zero", "fraction-zero.lrc",
     "{\"lyrics\":[{\"milliseconds\":1,\"text\":\"X\"}],\"metadata\":{"
     "\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":\"\","
     "\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":\"\"},"
     "\"offset\":0}",
     "", false},
    {"minute-leading-zero", "minute-leading-zero.lrc",
     "{\"lyrics\":[],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":"
     "\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "", true},
    {"minute-overflow", "minute-overflow.lrc",
     "{\"lyrics\":[],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":"
     "\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "lrc.timestamp-range", false},
    {"seconds-overflow", "seconds-overflow.lrc",
     "{\"lyrics\":[],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":"
     "\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "lrc.seconds", false},
    {"seconds-60", "seconds-60.lrc",
     "{\"lyrics\":[],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":"
     "\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "lrc.seconds", false},
    {"bad-seconds", "bad-seconds.lrc",
     "{\"lyrics\":[],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":"
     "\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "lrc.seconds", false},
    {"bad-fraction", "bad-fraction.lrc",
     "{\"lyrics\":[],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":"
     "\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "lrc.fraction", false},
    {"invalid-offset", "invalid-offset.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"X\"}],\"metadata\":{"
     "\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":\"\","
     "\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":\"\"},"
     "\"offset\":0}",
     "lrc.offset", false},
    {"overflow-offset", "overflow-offset.lrc", "", "lrc.offset", false},
    {"empty-seconds", "empty-seconds.lrc",
     "{\"lyrics\":[],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":"
     "\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "lrc.seconds", false},
    {"empty-fraction", "empty-fraction.lrc",
     "{\"lyrics\":[],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":"
     "\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "lrc.fraction", false},
    {"spaced-seconds", "spaced-seconds.lrc",
     "{\"lyrics\":[],\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":"
     "\"\",\"editor\":\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\","
     "\"version\":\"\"},\"offset\":0}",
     "lrc.seconds", false},
    {"literal-bad-tag", "literal-bad-tag.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"[00:xx]literal\"}],"
     "\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":"
     "\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":"
     "\"\"},\"offset\":0}",
     "", false},
    {"literal-seconds-60", "literal-seconds-60.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"[00:60]literal\"}],"
     "\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":"
     "\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":"
     "\"\"},\"offset\":0}",
     "", false},
    {"literal-meta-tag", "literal-meta-tag.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"[foo:bar]literal\"}],"
     "\"metadata\":{\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":"
     "\"\",\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":"
     "\"\"},\"offset\":0}",
     "", false},
    {"unicode-offset-space", "unicode-offset-space.lrc",
     "{\"lyrics\":[{\"milliseconds\":2000,\"text\":\"X\"}],\"metadata\":{"
     "\"album\":\"\",\"artist\":\"\",\"author\":\"\",\"editor\":\"\","
     "\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":\"\"},"
     "\"offset\":0}",
     "", false},
    {"unicode-metadata-space", "unicode-metadata-space.lrc",
     "{\"lyrics\":[{\"milliseconds\":1000,\"text\":\"X\"}],\"metadata\":{"
     "\"album\":\"\",\"artist\":\"Artist　\",\"author\":\"\",\"editor\":\"\","
     "\"length\":\"\",\"lrc_creator\":\"\",\"title\":\"\",\"version\":\"\"},"
     "\"offset\":0}",
     "", false}};
