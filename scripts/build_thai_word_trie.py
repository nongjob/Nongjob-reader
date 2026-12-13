#!/usr/bin/env python3
"""Convert a UTF-8 Thai word list (one word per line) to the optional SD trie."""
import argparse
import pathlib
import struct

def build(words):
    root = {}
    for word in words:
        word = word.strip()
        if not word or word.startswith("#"):
            continue
        if len(word) > 64 or any(not 0x0E01 <= ord(c) <= 0x0E5B for c in word):
            raise ValueError(f"Unsupported Thai word: {word!r}")
        node = root
        for char in word:
            node = node.setdefault(ord(char) - 0x0E00, {})
        node[0] = True
    queue = [(0, root)]
    records = []
    for label, node in queue:
        children = sorted((key, value) for key, value in node.items() if key)
        first = len(queue) if children else 0
        queue.extend(children)
        records.append(struct.pack("<IBBBB", first, len(children), label, int(0 in node), 0))
        if len(queue) > 2_000_000:
            raise ValueError("Dictionary exceeds firmware node limit")
    return b"THW1" + struct.pack("<I", len(records)) + b"".join(records)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("wordlist", type=pathlib.Path)
    parser.add_argument("output", type=pathlib.Path)
    args = parser.parse_args()
    args.output.write_bytes(build(args.wordlist.read_text(encoding="utf-8-sig").splitlines()))

if __name__ == "__main__":
    main()
