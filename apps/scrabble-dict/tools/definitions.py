"""Write data/definitions.tsv from the WordNet 3.0 package and the word list.

    uv run --no-project --with nltk python tools/definitions.py wordnet.zip words.txt

wordnet.zip is nltk_data's corpora/wordnet.zip, words.txt the normalized list
from a build. The output is committed, so building the app needs neither.
"""
import hashlib
import sys
import tempfile
import zipfile
from pathlib import Path

import nltk
from nltk.corpus import wordnet as wn

ROOT = Path(__file__).resolve().parent.parent
SHA256 = "cbda5ea6eef7f36a97a43d4a75f85e07fccbb4f23657d27b4ccbc93e2646ab59"

archive, word_list = Path(sys.argv[1]), Path(sys.argv[2])
if hashlib.sha256(archive.read_bytes()).hexdigest() != SHA256:
    sys.exit("unexpected WordNet archive")
folder = tempfile.mkdtemp()
with zipfile.ZipFile(archive) as z:
    z.extractall(Path(folder) / "corpora")
    (ROOT / "data/WORDNET-LICENSE.txt").write_bytes(z.read("wordnet/LICENSE"))
nltk.data.path.insert(0, folder)

NAMES = {"n": "noun", "v": "verb", "a": "adj.", "s": "adj.", "r": "adv."}


def senses(word):
    """The two most common meanings written in lowercase: no names or symbols."""
    found = []
    for order, synset in enumerate(wn.synsets(word)):
        for lemma in synset.lemmas():
            # morphy can return other words; keep only this spelling.
            if lemma.name() == word:
                found.append((-lemma.count(), order, f"{NAMES[synset.pos()]}: {synset.definition()}"))
                break
    return [text for _, _, text in sorted(found)[:2]]


words = word_list.read_text().split()
known = set(words)
lines = []
for upper in words:
    word = upper.lower()
    text = senses(word)
    if not text and len(word) > 2:
        for pos in "nvar":
            base = wn.morphy(word, pos)
            if base and base != word and len(base) > 1 and senses(base):
                # Point at the base entry when the list has it, else copy it.
                text = [f"={base.upper()}"] if base.upper() in known else senses(base)
                break
    if text:
        lines.append("\t".join([upper, *text]))
(ROOT / "data/definitions.tsv").write_text("\n".join(sorted(lines)) + "\n")
print(f"{len(lines)} of {len(words)} words have a definition")
