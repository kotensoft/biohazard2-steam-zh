#!/usr/bin/env python3
"""Export editable Simplified Chinese text only, from an owner's local RE2 archive."""
import argparse
import csv
import io
import json
from pathlib import Path
import re
import tarfile

PREFIX = "project/local-dialog/"
DOC = re.compile(r"file([0-9a-f]{2})-zh\.json\Z")
DRAFT = re.compile(r"(?:stage[1-7](?:-entry|-middle|-tail)?|rpd-[a-z]+|street-sherry)-zh-draft\.tsv\Z")
DATA = {"document-titles.tsv", "dialog-work-verified-format.csv"}
HEX = re.compile(r"[0-9a-f]{16}\Z")
ROOM = re.compile(r"japanese/Pl[01]/Rdt/ROOM[0-9A-Fa-f]{4}\.RDT\Z")
# Fail closed on common checkout paths, credentials and network identifiers.
PRIVATE = re.compile(r"(?i)(?:https?://|(?:/home/|/data/|/Users/)|[a-z]:[\\/]|"
                     r"[\w.+-]+@[\w.-]+\.[a-z]{2,}|"
                     r"\b\d{1,3}(?:\.\d{1,3}){3}\b|"
                     r"(?:api[_-]?key|password|access[_-]?token)\s*[:=])")


def zh(text):
    if (not isinstance(text, str) or len(text) > 3000 or PRIVATE.search(text)
            or any(ord(c) < 32 and c not in "\t\n" for c in text)):
        raise ValueError("Unexpected text or private-looking value in translation source")
    return text


def collect(archive):
    docs, drafts, titles, aligned, seen = {}, {}, {}, [], set()
    with tarfile.open(archive,"r:zst") as tar:
        for m in tar:
            if not m.name.startswith(PREFIX):
                continue
            leaf = m.name[len(PREFIX):]
            doc, draft = DOC.fullmatch(leaf), DRAFT.fullmatch(leaf)
            if not (doc or draft or leaf in DATA):
                continue
            if leaf in seen or not m.isfile() or m.size > 2*1024*1024:
                raise ValueError("Repeated, linked, or oversized translation input")
            seen.add(leaf)
            f = tar.extractfile(m)
            if f is None:
                raise ValueError("Unreadable translation input")
            with f:
                content = f.read().decode("utf-8-sig")
            if doc:
                parsed = json.loads(content)
                pages = parsed["pages"]
                if (not isinstance(pages, dict) or any(not p.isdecimal() for p in pages)
                        or not all(lines is None or isinstance(lines,list) for lines in pages.values())):
                    raise ValueError("Unexpected translated document schema")
                docs[doc[1]] = {k:None if lines is None else
                                [[zh(v) for v in line] if isinstance(line,list) else zh(line) for line in lines]
                                for k,lines in pages.items()}
            elif draft:
                rows = []
                for raw in csv.reader(io.StringIO(content), delimiter="\t", quoting=csv.QUOTE_NONE):
                    if not raw or raw[0].startswith("#"):
                        continue
                    if len(raw) not in (2,3) or not HEX.fullmatch(raw[0]):
                        raise ValueError(f"Unexpected hash/text schema: {leaf}")
                    rows.append({"source_key":raw[0],"zh":zh(raw[1])})
                drafts[leaf.removesuffix("-zh-draft.tsv")]=rows
            elif leaf=="document-titles.tsv":
                it = csv.reader(io.StringIO(content), delimiter="\t")
                next(it, None)
                for row in it:
                    if len(row)!=3 or not re.fullmatch(r"[0-9A-Fa-f]{2}",row[0]):
                        raise ValueError("Unexpected document title schema")
                    titles[row[0].lower()]=zh(row[2])
            else:
                for raw in csv.DictReader(io.StringIO(content)):
                    if not (text:=raw.get("Simplified Chinese","").strip()):
                        continue
                    path=raw["JP room"]
                    if not ROOM.fullmatch(path) or not raw["slot"].isdigit() or not HEX.fullmatch(raw["source slot SHA256 prefix"]):
                        raise ValueError("Unsupported aligned dialogue record")
                    aligned.append({"room":path,"slot":int(raw["slot"]),"source_key":raw["source slot SHA256 prefix"],"zh":zh(text)})
    if not docs or not titles or not drafts:
        raise ValueError("Translation input incomplete")
    return {"document_pages":docs,"document_titles":titles,
            "dialogue_editorial_drafts":drafts,"aligned_source_slots":aligned}


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument("local_archive",type=Path)
    ap.add_argument("new_output",type=Path)
    a=ap.parse_args()
    result=collect(a.local_archive)
    with a.new_output.open("x",encoding="utf-8",newline="\n") as out:
        json.dump(result,out,ensure_ascii=False,indent=2,sort_keys=True)
        out.write("\n")
    print(f"{len(result['document_pages'])} documents, {len(result['document_titles'])} titles, "
          f"{sum(map(len,result['dialogue_editorial_drafts'].values()))} draft rows, "
          f"{len(result['aligned_source_slots'])} aligned rows")


if __name__=="__main__":
    main()
