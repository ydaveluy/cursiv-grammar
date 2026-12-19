#pragma once
#include <string_view>
struct NativeCase {
  std::string_view name, file, native, error;
};
inline constexpr NativeCase nativeCases[]{
    {"ordinary", "ordinary.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\","
     "\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"+\",\"type\":\"gene\"}]}",
     ""},
    {"no-final-newline", "no-final-newline.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\","
     "\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"+\",\"type\":\"gene\"}]}",
     ""},
    {"no-header", "no-header.gff",
     "{\"directives\":[],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":["
     "\"g1\"],\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\"."
     "\",\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":"
     "\"1\",\"strand\":\"+\",\"type\":\"gene\"}]}",
     "gff3.version"},
    {"empty", "empty.gff", "{\"directives\":[],\"fasta\":[],\"features\":[]}",
     "gff3.version"},
    {"header-only", "header-only.gff",
     "{\"directives\":[\"gff-version 3\"],\"fasta\":[],\"features\":[]}", ""},
    {"comment-eof", "comment-eof.gff",
     "{\"directives\":[\"gff-version 3\"],\"fasta\":[],\"features\":[]}", ""},
    {"blank-lines", "blank-lines.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\","
     "\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"+\",\"type\":\"gene\"}]}",
     ""},
    {"crlf", "crlf.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\","
     "\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"+\",\"type\":\"gene\"}]}",
     ""},
    {"punctuation", "punctuation.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"kinase(beta)/"
     "alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\",\"score\":\".\","
     "\"seqid\":\"chr1\",\"source\":\"maker/"
     "v2[1]\",\"start\":\"1\",\"strand\":\"+\",\"type\":\"gene\"}]}",
     ""},
    {"unicode", "unicode.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Élodie\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\","
     "\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"+\",\"type\":\"gene\"}]}",
     ""},
    {"multi-values", "multi-values.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"Dbxref\":[\"GenBank:"
     "X\",\"GeneID:42\"],\"ID\":[\"g1\"],\"Name\":[\"Alpha\"],\"Parent\":["
     "\"p1\",\"p2\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\",\"score\":\"."
     "\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\",\"strand\":"
     "\"+\",\"type\":\"gene\"}]}",
     ""},
    {"encoded", "encoded.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"],\"Note\":[\"a;b,c=d\\tx%\"]},\"end\":\"10\","
     "\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":\"chr1\","
     "\"source\":\"RefSeq\",\"start\":\"1\",\"strand\":\"+\",\"type\":\"gene\"}"
     "]}",
     ""},
    {"empty-value", "empty-value.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"],\"Note\":[]},\"end\":\"10\",\"extra\":[],\"phase\":"
     "\".\",\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":"
     "\"1\",\"strand\":\"+\",\"type\":\"gene\"}]}",
     "gff3.attribute"},
    {"trailing-semi", "trailing-semi.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\","
     "\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"+\",\"type\":\"gene\"}]}",
     ""},
    {"repeated-keys", "repeated-keys.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"Alias\":[\"a\",\"b\","
     "\"c\"],\"ID\":[\"g1\"],\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],"
     "\"phase\":\".\",\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\","
     "\"start\":\"1\",\"strand\":\"+\",\"type\":\"gene\"}]}",
     ""},
    {"empty-list-part", "empty-list-part.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"Alias\":[\"a\",\"\","
     "\"b\",\"\"],\"ID\":[\"g1\"],\"Name\":[\"Alpha\"]},\"end\":\"10\","
     "\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":\"chr1\","
     "\"source\":\"RefSeq\",\"start\":\"1\",\"strand\":\"+\",\"type\":\"gene\"}"
     "]}",
     ""},
    {"flag-attribute", "flag-attribute.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"],\"flag\":[]},\"end\":\"10\",\"extra\":[],\"phase\":"
     "\".\",\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":"
     "\"1\",\"strand\":\"+\",\"type\":\"gene\"}]}",
     "gff3.attribute"},
    {"raw-equals", "raw-equals.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"],\"Note\":[\"a=b\"]},\"end\":\"10\",\"extra\":[],"
     "\"phase\":\".\",\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\","
     "\"start\":\"1\",\"strand\":\"+\",\"type\":\"gene\"}]}",
     "gff3.attribute-value"},
    {"missing-attrs", "missing-attrs.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\".\":[]},\"end\":"
     "\"10\",\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":\"chr1\","
     "\"source\":\"RefSeq\",\"start\":\"1\",\"strand\":\"+\",\"type\":\"gene\"}"
     "]}",
     ""},
    {"empty-attrs", "empty-attrs.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{},\"end\":\"10\","
     "\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":\"chr1\","
     "\"source\":\"RefSeq\",\"start\":\"1\",\"strand\":\"+\",\"type\":\"gene\"}"
     "]}",
     ""},
    {"eight-columns", "eight-columns.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{},\"end\":\"10\","
     "\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":\"chr1\","
     "\"source\":\"RefSeq\",\"start\":\"1\",\"strand\":\"+\",\"type\":\"gene\"}"
     "]}",
     "gff3.columns"},
    {"extra-columns", "extra-columns.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[\"custom\",\"unknown "
     "data\"],\"phase\":\".\",\"score\":\".\",\"seqid\":\"chr1\",\"source\":"
     "\"RefSeq\",\"start\":\"1\",\"strand\":\"+\",\"type\":\"gene\"}]}",
     "gff3.columns"},
    {"directives", "directives.gff",
     "{\"directives\":[\"gff-version 3\",\"sequence-region chr1 1 "
     "10\",\"#\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\","
     "\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"+\",\"type\":\"gene\"}]}",
     ""},
    {"score-exponent", "score-exponent.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\","
     "\"score\":\"1.25e-4\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":"
     "\"1\",\"strand\":\"+\",\"type\":\"gene\"}]}",
     ""},
    {"score-invalid", "score-invalid.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\","
     "\"score\":\"bad\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":"
     "\"1\",\"strand\":\"+\",\"type\":\"gene\"}]}",
     "gff3.score"},
    {"strand-question", "strand-question.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\","
     "\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"?\",\"type\":\"gene\"}]}",
     ""},
    {"strand-invalid", "strand-invalid.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\","
     "\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"x\",\"type\":\"gene\"}]}",
     "gff3.strand"},
    {"phase-invalid", "phase-invalid.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\"3\","
     "\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"+\",\"type\":\"gene\"}]}",
     "gff3.phase"},
    {"start-zero", "start-zero.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],\"phase\":\".\","
     "\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":\"0\","
     "\"strand\":\"+\",\"type\":\"gene\"}]}",
     "gff3.coordinate"},
    {"reversed", "reversed.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"1\",\"extra\":[],\"phase\":\".\","
     "\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\",\"start\":"
     "\"10\",\"strand\":\"+\",\"type\":\"gene\"}]}",
     "gff3.range"},
    {"position-invalid", "position-invalid.gff", "", "gff3.coordinate"},
    {"long-position", "long-position.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[],\"features\":[{\"attributes\":{\"ID\":[\"g1\"],"
     "\"Name\":[\"Alpha\"]},\"end\":\"99999999999999999999999999999999999\","
     "\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":\"chr1\","
     "\"source\":\"RefSeq\",\"start\":\"1\",\"strand\":\"+\",\"type\":\"gene\"}"
     "]}",
     ""},
    {"fasta", "fasta.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[{\"name\":\"chr1\",\"sequence\":\"ACGTACGTAC\"},{"
     "\"name\":\"chr2\",\"sequence\":\"NNNN\"}],\"features\":[{\"attributes\":{"
     "\"ID\":[\"g1\"],\"Name\":[\"Alpha\"]},\"end\":\"10\",\"extra\":[],"
     "\"phase\":\".\",\"score\":\".\",\"seqid\":\"chr1\",\"source\":\"RefSeq\","
     "\"start\":\"1\",\"strand\":\"+\",\"type\":\"gene\"}]}",
     ""},
    {"fasta-no-final-newline", "fasta-no-final-newline.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[{\"name\":\"chr1\",\"sequence\":\"ACGTACGTAC\"}],"
     "\"features\":[{\"attributes\":{\"ID\":[\"g1\"],\"Name\":[\"Alpha\"]},"
     "\"end\":\"10\",\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":"
     "\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\",\"strand\":\"+\",\"type\":"
     "\"gene\"}]}",
     ""},
    {"bare-fasta", "bare-fasta.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[{\"name\":\"chr1\",\"sequence\":\"ACGTACGTAC\"}],"
     "\"features\":[{\"attributes\":{\"ID\":[\"g1\"],\"Name\":[\"Alpha\"]},"
     "\"end\":\"10\",\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":"
     "\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\",\"strand\":\"+\",\"type\":"
     "\"gene\"}]}",
     ""},
    {"fasta-leading-comment", "fasta-leading-comment.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[{\"name\":\"chr1\",\"sequence\":\"ACGTACGTAC\"}],"
     "\"features\":[{\"attributes\":{\"ID\":[\"g1\"],\"Name\":[\"Alpha\"]},"
     "\"end\":\"10\",\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":"
     "\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\",\"strand\":\"+\",\"type\":"
     "\"gene\"}]}",
     ""},
    {"fasta-spaced-header", "fasta-spaced-header.gff",
     "{\"directives\":[\"gff-version "
     "3\"],\"fasta\":[{\"name\":\"chr1\",\"sequence\":\"ACGTACGTAC\"}],"
     "\"features\":[{\"attributes\":{\"ID\":[\"g1\"],\"Name\":[\"Alpha\"]},"
     "\"end\":\"10\",\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":"
     "\"chr1\",\"source\":\"RefSeq\",\"start\":\"1\",\"strand\":\"+\",\"type\":"
     "\"gene\"}]}",
     ""},
    {"example-NC_001633", "example-NC_001633.gff",
     "{\"directives\":[\"gff-version 3\",\"sequence-region NC_001633.1 1 "
     "4009\",\"species "
     "http://www.ncbi.nlm.nih.gov/Taxonomy/Browser/"
     "wwwtax.cgi?id=32625\",\"#\"],\"fasta\":[],\"features\":[{\"attributes\":{"
     "\"Dbxref\":[\"taxon:32625\"],\"ID\":[\"id0\"],\"country\":[\"Australia\"]"
     ",\"gbkey\":[\"Src\"],\"genome\":[\"genomic\"],\"mol_type\":[\"genomic "
     "RNA\"]},\"end\":\"4009\",\"extra\":[],\"phase\":\".\",\"score\":\".\","
     "\"seqid\":\"NC_001633.1\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"+\",\"type\":\"region\"},{\"attributes\":{\"Dbxref\":["
     "\"GeneID:1497109\"],\"ID\":[\"gene0\"],\"Name\":[\"MBVgp1\"],\"gbkey\":["
     "\"Gene\"],\"locus_tag\":[\"MBVgp1\"]},\"end\":\"600\",\"extra\":[],"
     "\"phase\":\".\",\"score\":\".\",\"seqid\":\"NC_001633.1\",\"source\":"
     "\"RefSeq\",\"start\":\"61\",\"strand\":\"+\",\"type\":\"gene\"},{"
     "\"attributes\":{\"Dbxref\":[\"Genbank:NP_042508.1\",\"GeneID:1497109\"],"
     "\"ID\":[\"cds0\"],\"Name\":[\"NP_042508.1\"],\"Parent\":[\"gene0\"],"
     "\"gbkey\":[\"CDS\"],\"product\":[\"hypothetical "
     "protein\"],\"protein_id\":[\"NP_042508.1\"]},\"end\":\"600\",\"extra\":[]"
     ",\"phase\":\"0\",\"score\":\".\",\"seqid\":\"NC_001633.1\",\"source\":"
     "\"RefSeq\",\"start\":\"61\",\"strand\":\"+\",\"type\":\"CDS\"},{"
     "\"attributes\":{\"Dbxref\":[\"GeneID:1497107\"],\"ID\":[\"gene1\"],"
     "\"Name\":[\"MBVgp3\"],\"gbkey\":[\"Gene\"],\"locus_tag\":[\"MBVgp3\"]},"
     "\"end\":\"3144\",\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":"
     "\"NC_001633.1\",\"source\":\"RefSeq\",\"start\":\"68\",\"strand\":\"+\","
     "\"type\":\"gene\"},{\"attributes\":{\"Dbxref\":[\"Genbank:NP_042510.2\","
     "\"GeneID:1497107\"],\"ID\":[\"cds1\"],\"Name\":[\"NP_042510.2\"],"
     "\"Note\":[\"The frameshifting site was predicted based on homology with "
     "luteoviruses.\"],\"Parent\":[\"gene1\"],\"gbkey\":[\"CDS\"],\"product\":["
     "\"hypothetical "
     "protein\"],\"protein_id\":[\"NP_042510.2\"]},\"end\":\"1594\",\"extra\":["
     "],\"phase\":\"0\",\"score\":\".\",\"seqid\":\"NC_001633.1\",\"source\":"
     "\"RefSeq\",\"start\":\"68\",\"strand\":\"+\",\"type\":\"CDS\"},{"
     "\"attributes\":{\"Dbxref\":[\"Genbank:NP_042510.2\",\"GeneID:1497107\"],"
     "\"ID\":[\"cds1\"],\"Name\":[\"NP_042510.2\"],\"Note\":[\"The "
     "frameshifting site was predicted based on homology with "
     "luteoviruses.\"],\"Parent\":[\"gene1\"],\"gbkey\":[\"CDS\"],\"product\":["
     "\"hypothetical "
     "protein\"],\"protein_id\":[\"NP_042510.2\"]},\"end\":\"3144\",\"extra\":["
     "],\"phase\":\"0\",\"score\":\".\",\"seqid\":\"NC_001633.1\",\"source\":"
     "\"RefSeq\",\"start\":\"1594\",\"strand\":\"+\",\"type\":\"CDS\"},{"
     "\"attributes\":{\"Dbxref\":[\"GeneID:1497108\"],\"ID\":[\"gene2\"],"
     "\"Name\":[\"MBVgp2\"],\"gbkey\":[\"Gene\"],\"locus_tag\":[\"MBVgp2\"]},"
     "\"end\":\"2041\",\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":"
     "\"NC_001633.1\",\"source\":\"RefSeq\",\"start\":\"68\",\"strand\":\"+\","
     "\"type\":\"gene\"},{\"attributes\":{\"Dbxref\":[\"Genbank:NP_042509.1\","
     "\"GeneID:1497108\"],\"ID\":[\"cds2\"],\"Name\":[\"NP_042509.1\"],"
     "\"Parent\":[\"gene2\"],\"gbkey\":[\"CDS\"],\"product\":[\"hypothetical "
     "protein\"],\"protein_id\":[\"NP_042509.1\"]},\"end\":\"2041\",\"extra\":["
     "],\"phase\":\"0\",\"score\":\".\",\"seqid\":\"NC_001633.1\",\"source\":"
     "\"RefSeq\",\"start\":\"68\",\"strand\":\"+\",\"type\":\"CDS\"},{"
     "\"attributes\":{\"Dbxref\":[\"GeneID:1497106\"],\"ID\":[\"gene3\"],"
     "\"Name\":[\"MBVgp4\"],\"gbkey\":[\"Gene\"],\"locus_tag\":[\"MBVgp4\"]},"
     "\"end\":\"3759\",\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":"
     "\"NC_001633.1\",\"source\":\"RefSeq\",\"start\":\"3163\",\"strand\":\"+"
     "\",\"type\":\"gene\"},{\"attributes\":{\"Dbxref\":[\"Genbank:NP_042511."
     "1\",\"GeneID:1497106\"],\"ID\":[\"cds3\"],\"Name\":[\"NP_042511.1\"],"
     "\"Note\":[\"orf4\"],\"Parent\":[\"gene3\"],\"gbkey\":[\"CDS\"],"
     "\"product\":[\"coat "
     "protein\"],\"protein_id\":[\"NP_042511.1\"]},\"end\":\"3759\",\"extra\":["
     "],\"phase\":\"0\",\"score\":\".\",\"seqid\":\"NC_001633.1\",\"source\":"
     "\"RefSeq\",\"start\":\"3163\",\"strand\":\"+\",\"type\":\"CDS\"}]}",
     ""},
    {"example-NC_001792", "example-NC_001792.gff",
     "{\"directives\":[\"gff-version 3\",\"sequence-region NC_001792.2 1 "
     "1758\",\"species "
     "http://www.ncbi.nlm.nih.gov/Taxonomy/Browser/"
     "wwwtax.cgi?id=133704\",\"#\"],\"fasta\":[],\"features\":[{\"attributes\":"
     "{\"Dbxref\":[\"taxon:133704\"],\"ID\":[\"id0\"],\"Is_circular\":["
     "\"true\"],\"gbkey\":[\"Src\"],\"genome\":[\"genomic\"],\"mol_type\":["
     "\"genomic "
     "DNA\"]},\"end\":\"1758\",\"extra\":[],\"phase\":\".\",\"score\":\".\","
     "\"seqid\":\"NC_001792.2\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"+\",\"type\":\"region\"},{\"attributes\":{\"ID\":[\"id1\"],"
     "\"gbkey\":[\"stem_loop\"],\"part\":[\"1/"
     "2\"]},\"end\":\"1758\",\"extra\":[],\"phase\":\".\",\"score\":\".\","
     "\"seqid\":\"NC_001792.2\",\"source\":\"RefSeq\",\"start\":\"1747\","
     "\"strand\":\"+\",\"type\":\"stem_loop\"},{\"attributes\":{\"ID\":["
     "\"id1\"],\"gbkey\":[\"stem_loop\"],\"part\":[\"2/"
     "2\"]},\"end\":\"21\",\"extra\":[],\"phase\":\".\",\"score\":\".\","
     "\"seqid\":\"NC_001792.2\",\"source\":\"RefSeq\",\"start\":\"1\","
     "\"strand\":\"+\",\"type\":\"stem_loop\"},{\"attributes\":{\"Dbxref\":["
     "\"GeneID:7693233\"],\"ID\":[\"gene0\"],\"Name\":[\"V1\"],\"gbkey\":["
     "\"Gene\"],\"gene\":[\"V1\"],\"locus_tag\":[\"PCVgp1\"]},\"end\":\"993\","
     "\"extra\":[],\"phase\":\".\",\"score\":\".\",\"seqid\":\"NC_001792.2\","
     "\"source\":\"RefSeq\",\"start\":\"55\",\"strand\":\"+\",\"type\":"
     "\"gene\"},{\"attributes\":{\"Dbxref\":[\"Genbank:NP_065678.1\",\"GeneID:"
     "7693233\"],\"ID\":[\"cds0\"],\"Name\":[\"NP_065678.1\"],\"Parent\":["
     "\"gene0\"],\"gbkey\":[\"CDS\"],\"gene\":[\"V1\"],\"product\":["
     "\"replication-associated "
     "protein\"],\"protein_id\":[\"NP_065678.1\"]},\"end\":\"993\",\"extra\":[]"
     ",\"phase\":\"0\",\"score\":\".\",\"seqid\":\"NC_001792.2\",\"source\":"
     "\"RefSeq\",\"start\":\"55\",\"strand\":\"+\",\"type\":\"CDS\"},{"
     "\"attributes\":{\"Dbxref\":[\"GeneID:7693232\"],\"ID\":[\"gene1\"],"
     "\"Name\":[\"C1\"],\"gbkey\":[\"Gene\"],\"gene\":[\"C1\"],\"locus_tag\":["
     "\"PCVgp2\"]},\"end\":\"1730\",\"extra\":[],\"phase\":\".\",\"score\":\"."
     "\",\"seqid\":\"NC_001792.2\",\"source\":\"RefSeq\",\"start\":\"1038\","
     "\"strand\":\"-\",\"type\":\"gene\"},{\"attributes\":{\"Dbxref\":["
     "\"Genbank:NP_065679.1\",\"GeneID:7693232\"],\"ID\":[\"cds1\"],\"Name\":["
     "\"NP_065679.1\"],\"Parent\":[\"gene1\"],\"gbkey\":[\"CDS\"],\"gene\":["
     "\"C1\"],\"product\":[\"capsid "
     "protein\"],\"protein_id\":[\"NP_065679.1\"]},\"end\":\"1730\",\"extra\":["
     "],\"phase\":\"0\",\"score\":\".\",\"seqid\":\"NC_001792.2\",\"source\":"
     "\"RefSeq\",\"start\":\"1038\",\"strand\":\"-\",\"type\":\"CDS\"}]}",
     ""}};
