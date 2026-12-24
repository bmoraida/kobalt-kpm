# Word list: ENABLE2K

`enable2k.txt` is the Enhanced North American Benchmark LExicon (ENABLE),
2K edition, master list, by Alan Beale and contributors. Its authors released
it into the public domain and ask that they be credited as originators. Their
statement is in [README-enable2k.txt](README-enable2k.txt).

- Source: <https://github.com/BartMassey/wordlists>
- Revision: `af52415c13af809bd8757a40f17f46e79d09583c`
- File: `enable2k.txt.gz`, SHA-256 `2c1093669cd16439bdb0a693a0058626c9c9f82e59244c9b0bde89515d44d3ad`
- Uncompressed (as stored here): 173528 words, SHA-256 `2262de288ddc2b2ccfb2e46119fb25f02311af5ba1e1a77802817b76268dff99`

`tools/normalize.cmake` verifies that checksum, uppercases and sorts the list.
This is not an official tournament list and differs from NWL and Collins.

# Definitions: WordNet 3.0

`definitions.tsv` is derived from WordNet 3.0, Copyright 2006 Princeton
University, under the licence in [WORDNET-LICENSE.txt](WORDNET-LICENSE.txt).
`tools/definitions.py` builds it from the `wordnet.zip` package of
[NLTK data](https://www.nltk.org/nltk_data/) and pins that file's checksum. It
keeps up to two meanings per word, leaves out names and symbols written with
capitals, and points plurals and verb endings at their base word.
