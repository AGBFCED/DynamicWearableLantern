#!/usr/bin/env python3
from pathlib import Path
from hashlib import sha256
import argparse
import json
import struct

BASE_DIGEST = "82c3dc0e14ad71c9c482c40bd7246d11ee0351a9a80fe20a974f390746455769"
P = lambda fmt, *items: struct.pack("<" + fmt, *items)
U = lambda fmt, data, offset=0: struct.unpack_from("<" + fmt, data, offset)
ID = lambda local: 0x01000000 | local
IRON = 0x0005ACE4
LEATHER_STRIPS = 0x000800E4
REFINED_MOONSTONE = 0x0005AD9F
DWARVEN_METAL = 0x000DB8A2
SILVER = 0x0005ACE3
FIREWOOD = 0x0006F993
FORGE = 0x00088105
VENDOR_ITEM_CLOTHING = 0x0008F95B

RECIPES = {
    ID(0x82A): ("Dunmer", ((IRON, 2), (LEATHER_STRIPS, 1))),
    ID(0x82B): ("Altmer", ((REFINED_MOONSTONE, 1), (LEATHER_STRIPS, 2))),
    ID(0x82C): ("Dwemer", ((DWARVEN_METAL, 2), (LEATHER_STRIPS, 1))),
    ID(0x82D): ("Khajiit", ((SILVER, 1), (LEATHER_STRIPS, 2))),
    ID(0x82E): ("Argonian", ((FIREWOOD, 2), (IRON, 1), (LEATHER_STRIPS, 1))),
}


def fields(record):
    assert len(record) == 24 + U("I", record, 4)[0]
    cursor = 24
    while cursor < len(record):
        tag, length = U("4sH", record, cursor)
        start = cursor + 6
        cursor = start + length
        assert tag != b"XXXX" and cursor <= len(record)
        yield tag, record[start:cursor]


def encode_fields(record, rows):
    assert U("I", record, 8)[0] & 0x40000 == 0  # uncompressed records
    payload = b"".join(P("4sH", key, len(value)) + value for key, value in rows)
    return record[:4] + P("I", len(payload)) + record[8:24] + payload


def parse(binary):
    tag, size, flags, fid = U("4sIII", binary)
    assert tag == b"TES4" and flags & 0x200 and fid == 0
    i = size + 24
    head = binary[:i]
    assert [v for k, v in fields(head) if k == b"MAST"] == [b"Skyrim.esm\0"]
    groups = []
    records = {}
    while i < len(binary):
        tag, size, label, group_type = U("4sI4sI", binary, i)
        assert tag == b"GRUP" and size >= 24 and group_type == 0
        end = i + size
        assert end <= len(binary)
        hdr = binary[i:i+24]
        i += 24
        block = []
        while i < end:
            tag, size, flags, fid = U("4sIII", binary, i)
            assert tag == label and fid not in records and i + size + 24 <= end
            record = binary[i:i+24+size]
            records[fid] = record
            block.append((fid, record))
            i += 24 + size
        groups.append((hdr, block))
    assert len(records) == 28 and len(groups) == 8
    return head, groups, records


def recipe(record, materials):
    replaced = []
    for tag, data in fields(record):
        if tag == b"CNTO":
            continue
        if tag == b"COCT":
            replaced.append((tag, P("I", len(materials))))
            replaced.extend((b"CNTO", P("II", form, count)) for form, count in materials)
        else:
            replaced.append((tag, data))
    return encode_fields(record, replaced)


def build(binary):
    assert sha256(binary).hexdigest() == BASE_DIGEST, "need known DWL 0.6.2 ESP"
    old_head, old_groups, old_records = parse(binary)
    groups = [old_head]
    for header, rows in old_groups:
        data = b"".join(recipe(r, RECIPES[fid][1]) if fid in RECIPES else r for fid, r in rows)
        groups.extend((header[:4] + P("I", 24 + len(data)) + header[8:], data))
    new = b"".join(groups)
    verify(new, old_head, old_records)
    return new


def verify(new, old_head, old_records):
    head, _, records = parse(new)
    assert head == old_head and records.keys() == old_records.keys()
    assert {k for k in records if records[k] != old_records[k]} == set(RECIPES) - {ID(0x82A)}
    for i, (fid, (race, materials)) in enumerate(RECIPES.items()):
        rows = list(fields(records[fid]))
        r = dict(rows)
        assert U("I", r[b"BNAM"]) == (FORGE,)
        assert U("I", r[b"CNAM"]) == (ID(0x820+i),)
        assert U("H", r[b"NAM1"]) == (1,)
        assert U("I", r[b"COCT"]) == (len(materials),)
        assert b"CTDA" not in r and b"CIS1" not in r and b"CIS2" not in r
        assert tuple(U("II", v) for k, v in rows if k == b"CNTO") == materials
        assert records[ID(0x820+i)][:4] == b"ARMO"
        assert P("I", VENDOR_ITEM_CLOTHING) in dict(fields(records[ID(0x820+i)]))[b"KWDA"]
    stock = list(fields(records[ID(0x815)]))
    assert dict(stock)[b"LVLF"] == b"\x04"  # Use All (not random one entry)
    assert dict(stock)[b"LVLD"] == b"\x00"  # chance none = 0
    assert dict(stock)[b"LLCT"] == b"\x08"
    assert [U("H2xIH2x", v) for k, v in stock if k == b"LVLO"] == [
        (1, ID(fid), count)
        for fid, count in [(0x80C,5),(0x801,1),(0x813,1),*((0x820+i,1) for i in range(5))]
    ]


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("base", type=Path)
    parser.add_argument("output", type=Path)
    parser.add_argument("--manifest", type=Path)
    args = parser.parse_args()
    assert args.base.resolve() != args.output.resolve()
    new = build(args.base.read_bytes())
    args.output.write_bytes(new)
    manifest = {
        "output_sha256": sha256(new).hexdigest(),
        "master": "Skyrim.esm",
        "forge_keyword": f"{FORGE:08X}",
        "recipe_status": [{"local_id": f"{fid&0xFFF:03X}", "race": race, "ingredients": [(f"{form:08X}", count) for form,count in req]} for fid,(race,req) in RECIPES.items()],
        "stock": {"FormID_local": "815", "mode": "Use All", "new_lanterns_each": 1, "oil":5, "existing_item_records_unchanged": True},
        "tested_in_game": False,
    }
    print(json.dumps(manifest, indent=2))
    if args.manifest:
        args.manifest.write_text(json.dumps(manifest, indent=2)+"\n")


if __name__ == "__main__":
    main()
