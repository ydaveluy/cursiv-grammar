#pragma once
struct Case {
  const char* name;
  const char* source;
  const char* expected;
};
inline constexpr Case cases[] = {
    {"original-example-search1",
     "(upnp:class = \"object.container.album.musicAlbum\" and dc:title "
     "contains \"cap \\\"a\\\"\")",
     "{\"left\":{\"op\":0,\"property\":\"75706e703a636c617373\",\"value\":"
     "\"6f626a6563742e636f6e7461696e65722e616c62756d2e6d75736963416c62756d\"},"
     "\"op\":\"and\",\"right\":{\"op\":6,\"property\":\"64633a7469746c65\","
     "\"value\":\"63617020226122\"}}"},
    {"original-example-search2",
     "upnp:class derivedfrom \"object.item.audioItem.musicTrack\" and "
     "(upnp:album contains \"FindThis\")\n",
     "{\"left\":{\"op\":8,\"property\":\"75706e703a636c617373\",\"value\":"
     "\"6f626a6563742e6974656d2e617564696f4974656d2e6d75736963547261636b\"},"
     "\"op\":\"and\",\"right\":{\"op\":6,\"property\":\"75706e703a616c62756d\","
     "\"value\":\"46696e6454686973\"}}"},
    {"original-example-search3",
     "upnp:class derivedfrom \"object.item.audioItem.musicTrack\" and "
     "(upnp:artist contains \"FindThis\")\n",
     "{\"left\":{\"op\":8,\"property\":\"75706e703a636c617373\",\"value\":"
     "\"6f626a6563742e6974656d2e617564696f4974656d2e6d75736963547261636b\"},"
     "\"op\":\"and\",\"right\":{\"op\":6,\"property\":"
     "\"75706e703a617274697374\",\"value\":\"46696e6454686973\"}}"},
    {"original-example-search4",
     "upnp:class derivedfrom \"object.item.audioItem.musicTrack\" and "
     "(upnp:genre contains \"FindThis\")\n",
     "{\"left\":{\"op\":8,\"property\":\"75706e703a636c617373\",\"value\":"
     "\"6f626a6563742e6974656d2e617564696f4974656d2e6d75736963547261636b\"},"
     "\"op\":\"and\",\"right\":{\"op\":6,\"property\":\"75706e703a67656e7265\","
     "\"value\":\"46696e6454686973\"}}"},
    {"original-example-search5",
     "upnp:class derivedfrom \"object.item.audioItem.musicTrack\" and "
     "(dc:title = \"FindThis\")",
     "{\"left\":{\"op\":8,\"property\":\"75706e703a636c617373\",\"value\":"
     "\"6f626a6563742e6974656d2e617564696f4974656d2e6d75736963547261636b\"},"
     "\"op\":\"and\",\"right\":{\"op\":0,\"property\":\"64633a7469746c65\","
     "\"value\":\"46696e6454686973\"}}"},
    {"original-tests-existence",
     "(@id exists true) or (upnp:rating exists false)",
     "{\"left\":{\"op\":9,\"property\":\"406964\",\"value\":\"74727565\"},"
     "\"op\":\"or\",\"right\":{\"op\":9,\"property\":"
     "\"75706e703a726174696e67\",\"value\":\"66616c7365\"}}"},
    {"original-tests-operators",
     "upnp:episodeNumber != \"abc\" and upnp:episodeNumber < \"abc\" and "
     "upnp:episodeNumber <= \"abc\" and upnp:episodeNumber > \"abc\" and "
     "upnp:episodeNumber >= \"abc\" and dc:title doesNotContain \"spam\"",
     "{\"left\":{\"left\":{\"left\":{\"left\":{\"left\":{\"op\":1,\"property\":"
     "\"75706e703a657069736f64654e756d626572\",\"value\":\"616263\"},\"op\":"
     "\"and\",\"right\":{\"op\":2,\"property\":"
     "\"75706e703a657069736f64654e756d626572\",\"value\":\"616263\"}},\"op\":"
     "\"and\",\"right\":{\"op\":3,\"property\":"
     "\"75706e703a657069736f64654e756d626572\",\"value\":\"616263\"}},\"op\":"
     "\"and\",\"right\":{\"op\":4,\"property\":"
     "\"75706e703a657069736f64654e756d626572\",\"value\":\"616263\"}},\"op\":"
     "\"and\",\"right\":{\"op\":5,\"property\":"
     "\"75706e703a657069736f64654e756d626572\",\"value\":\"616263\"}},\"op\":"
     "\"and\",\"right\":{\"op\":7,\"property\":\"64633a7469746c65\",\"value\":"
     "\"7370616d\"}}"},
    {"original-tests-wildcard", "*", "\"wildcard\""},
    {"plain", "dc:title = \"abc\"",
     "{\"op\":0,\"property\":\"64633a7469746c65\",\"value\":\"616263\"}"},
    {"escaped-quote", "dc:title = \"a\\\"b\"",
     "{\"op\":0,\"property\":\"64633a7469746c65\",\"value\":\"612262\"}"},
    {"escaped-backslash", "dc:title = \"a\\\\b\"",
     "{\"op\":0,\"property\":\"64633a7469746c65\",\"value\":\"615c62\"}"},
    {"escaped-controls", "dc:title = \"a\\n\\t\\r\\b\\fb\"",
     "{\"op\":0,\"property\":\"64633a7469746c65\",\"value\":"
     "\"610a090d080c62\"}"},
    {"escaped-octal", "dc:title = \"\\101\\12\\377\"",
     "{\"op\":0,\"property\":\"64633a7469746c65\",\"value\":\"410aff\"}"},
    {"escaped-unknown", "dc:title = \"a\\qb\"",
     "{\"op\":0,\"property\":\"64633a7469746c65\",\"value\":\"617162\"}"},
    {"escaped-zero", "dc:title = \"a\\000b\"",
     "{\"op\":0,\"property\":\"64633a7469746c65\",\"value\":\"610062\"}"},
    {"single-quote", "dc:title = 'a\\nb'",
     "{\"op\":0,\"property\":\"64633a7469746c65\",\"value\":\"615c6e62\"}"},
    {"single-double", "dc:title = 'a\"b'",
     "{\"op\":0,\"property\":\"64633a7469746c65\",\"value\":\"612262\"}"},
    {"empty", "dc:title = \"\"",
     "{\"op\":0,\"property\":\"64633a7469746c65\",\"value\":\"\"}"},
    {"unicode", "dc:title = \"é𐀀\"",
     "{\"op\":0,\"property\":\"64633a7469746c65\",\"value\":\"c3a9f0908080\"}"},
    {"operator-upper", "dc:title CONTAINS \"a\"",
     "{\"op\":6,\"property\":\"64633a7469746c65\",\"value\":\"61\"}"},
    {"operator-mixed", "upnp:class DerivedFrom \"object.item\"",
     "{\"op\":8,\"property\":\"75706e703a636c617373\",\"value\":"
     "\"6f626a6563742e6974656d\"}"},
    {"operator-not-upper", "dc:title DOESNOTCONTAIN \"a\"",
     "{\"op\":7,\"property\":\"64633a7469746c65\",\"value\":\"61\"}"},
    {"bool-upper", "@id EXISTS TRUE",
     "{\"op\":9,\"property\":\"406964\",\"value\":\"74727565\"}"},
    {"bool-mixed", "@id ExIsTs FaLsE",
     "{\"op\":9,\"property\":\"406964\",\"value\":\"66616c7365\"}"},
    {"and-upper", "p = \"a\" AND q = \"b\"",
     "{\"left\":{\"op\":0,\"property\":\"70\",\"value\":\"61\"},\"op\":\"and\","
     "\"right\":{\"op\":0,\"property\":\"71\",\"value\":\"62\"}}"},
    {"or-mixed", "p = \"a\" Or q = \"b\"",
     "{\"left\":{\"op\":0,\"property\":\"70\",\"value\":\"61\"},\"op\":\"or\","
     "\"right\":{\"op\":0,\"property\":\"71\",\"value\":\"62\"}}"},
    {"precedence", "p = \"a\" or q = \"b\" and r = \"c\"",
     "{\"left\":{\"op\":0,\"property\":\"70\",\"value\":\"61\"},\"op\":\"or\","
     "\"right\":{\"left\":{\"op\":0,\"property\":\"71\",\"value\":\"62\"},"
     "\"op\":\"and\",\"right\":{\"op\":0,\"property\":\"72\",\"value\":\"63\"}}"
     "}"},
    {"left-assoc", "p = \"a\" or q = \"b\" or r = \"c\"",
     "{\"left\":{\"left\":{\"op\":0,\"property\":\"70\",\"value\":\"61\"},"
     "\"op\":\"or\",\"right\":{\"op\":0,\"property\":\"71\",\"value\":\"62\"}},"
     "\"op\":\"or\",\"right\":{\"op\":0,\"property\":\"72\",\"value\":\"63\"}"
     "}"},
    {"group", "(p = \"a\" or q = \"b\") and r = \"c\"",
     "{\"left\":{\"left\":{\"op\":0,\"property\":\"70\",\"value\":\"61\"},"
     "\"op\":\"or\",\"right\":{\"op\":0,\"property\":\"71\",\"value\":\"62\"}},"
     "\"op\":\"and\",\"right\":{\"op\":0,\"property\":\"72\",\"value\":\"63\"}"
     "}"},
    {"group-compact", "(p = \"a\")and(q = \"b\")",
     "{\"left\":{\"op\":0,\"property\":\"70\",\"value\":\"61\"},\"op\":\"and\","
     "\"right\":{\"op\":0,\"property\":\"71\",\"value\":\"62\"}}"},
    {"op-compact", "p =\"a\"",
     "{\"op\":0,\"property\":\"70\",\"value\":\"61\"}"},
    {"rel-compact", "p=\"a\"", nullptr},
    {"empty-lines", "\n\t( p = \"a\"\nOR q = \"b\" )\r\n",
     "{\"left\":{\"op\":0,\"property\":\"70\",\"value\":\"61\"},\"op\":\"or\","
     "\"right\":{\"op\":0,\"property\":\"71\",\"value\":\"62\"}}"},
    {"block-comment", "p /* note */ = \"a\"",
     "{\"op\":0,\"property\":\"70\",\"value\":\"61\"}"},
    {"line-comment", "# note\np = \"a\"",
     "{\"op\":0,\"property\":\"70\",\"value\":\"61\"}"},
    {"between-comment", "p = \"a\" /* c */ and q = \"b\"",
     "{\"left\":{\"op\":0,\"property\":\"70\",\"value\":\"61\"},\"op\":\"and\","
     "\"right\":{\"op\":0,\"property\":\"71\",\"value\":\"62\"}}"},
    {"multiline-string", "p = \"a\nb\"",
     "{\"op\":0,\"property\":\"70\",\"value\":\"610a62\"}"},
    {"property-case", "DC:Title = \"a\"",
     "{\"op\":0,\"property\":\"44433a5469746c65\",\"value\":\"61\"}"},
    {"property-hyphen", "upnp:my-prop = \"a\"", nullptr},
    {"property-dot", "p.foo = \"a\"", nullptr},
    {"property-unknown", "unknown:future = \"a\"",
     "{\"op\":0,\"property\":\"756e6b6e6f776e3a667574757265\",\"value\":"
     "\"61\"}"},
    {"property-unicode", "p:é = \"a\"", nullptr},
    {"wildcard-spaces", " \t*\n", "\"wildcard\""},
};
