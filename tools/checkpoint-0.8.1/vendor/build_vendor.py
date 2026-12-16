#!/usr/bin/env python3
"""Build DWL's ESL-flagged 0.8.x general-merchant stock from the exact 0.8.0 ESP.

The vanilla engine independently chooses the fuel stack and the lantern count.
Distinct lanterns are guaranteed by selecting one precomputed Use All subset, not
rolling multiple times with replacement. Each subset of a given size is equally
reachable; the 364 triples are routed via two equal banks of 182 entries.
"""
from argparse import ArgumentParser
from collections import Counter
from fractions import Fraction
from functools import lru_cache
from hashlib import sha256
from itertools import combinations
from pathlib import Path
import json
import struct
from zipfile import ZipFile

BASE_SHA = "39e8f00e278398be23cfeab78fccdcc258145eea4c6586b2805a957ab0e60440"
P = lambda fmt, *a: struct.pack("<" + fmt, *a)
U = lambda fmt, b, i=0: struct.unpack_from("<" + fmt, b, i)
F = lambda i: 0x01000000 | i
OIL, STOCK = F(0x80C), F(0x815)
LANTERNS = tuple(F(i) for i in (0x801, 0x813, *range(0x820, 0x825), *range(0x830, 0x837)))
USE_ALL = 0x04
VENDOR_CLOTHING = 0x0008F95B


def fields(record):
    assert len(record) == 24 + U("I", record, 4)[0]
    i = 24
    while i < len(record):
        k, size = U("4sH", record, i)
        i += 6
        assert k != b"XXXX" and i + size <= len(record)
        yield k, record[i:i+size]
        i += size


def make_record(rec, rows, fid=None):
    assert not U("I", rec, 8)[0] & 0x40000
    body = b"".join(P("4sH", k, len(v)) + v for k, v in rows)
    return rec[:4] + P("I", len(body)) + rec[8:12] + (rec[12:16] if fid is None else P("I", fid)) + rec[16:24] + body


def parse(b):
    root_start = U("I", b, 4)[0] + 24
    header = b[:root_start]
    assert header[:4] == b"TES4" and U("I", header, 8)[0] & 0x200
    assert [v for k,v in fields(header) if k == b"MAST"] == [b"Skyrim.esm\0"]
    groups, records = [], {}
    i = root_start
    while i < len(b):
        sig, size, group_name, group_type = U("4sI4sI", b, i)
        assert sig == b"GRUP" and group_type == 0 and i+24 <= i+size <= len(b)
        raw_header, end, out = b[i:i+24], i+size, []
        i += 24
        while i < end:
            sig, size = U("4sI", b, i)
            assert sig == group_name and (next_i:=i+24+size) <= end
            raw, fid = b[i:next_i], U("I",b,i+12)[0]
            assert fid not in records
            records[fid] = raw
            out.append(fid)
            i = next_i
        groups.append((raw_header,out))
    return header, groups, records


def bake(source):
    assert sha256(source).hexdigest() == BASE_SHA, "Unexpected ESP; use exact DWL 0.8.0"
    head, groups, records = parse(source)
    proto = records[STOCK]
    template = dict(fields(proto))
    version, old_count, next_id = U("fII", dict(fields(head))[b"HEDR"])
    assert old_count == len(groups) + len(records)
    added = {}

    def list_record(fid, editor_id, flags, entries):
        assert 0 <= flags <= USE_ALL and 0 < len(entries) <= 255
        assert len(set(ref for ref,n in entries)) == len(entries)
        return make_record(proto, [
            (b"EDID", editor_id.encode("ascii") + b"\0"),
            (b"OBND",template[b"OBND"]),
            (b"LVLD",b"\0"),  # Chance None = 0
            (b"LVLF",P("B",flags)),
            (b"LLCT",P("B",len(entries))),
            *((b"LVLO",P("H2xIH2x",1,ref,n)) for ref,n in entries),
        ], fid)

    def add(name, flags, entries):
        nonlocal next_id
        fid = F(next_id)
        assert next_id <= 0xFFF and fid not in added and fid not in records
        next_id += 1
        added[fid] = list_record(fid, name, flags, entries)
        return fid

    def select(name, entries):
        return add(name, 0, [(i,1) for i in entries])

    # Each quantity uses a unique child, avoiding engine/editor dedupe of
    # identical refs of the same level with only a changed count.
    oil_choices = [add(f"DWL_VendorOil_{n:02}",USE_ALL,[(OIL,n)]) for n in range(3,11)]
    oil_roll = select("DWL_VendorRollOil",oil_choices)
    singles = select("DWL_VendorRollOne",LANTERNS)

    def subsets(size):
        return [add(f"DWL_VendorSet{size}_{i:03}",USE_ALL,[(fid,1) for fid in xs])
                for i,xs in enumerate(combinations(LANTERNS,size),1)]

    pairs = select("DWL_VendorRollTwo",subsets(2))
    threes = subsets(3)
    assert len(threes) == 364
    triples = select("DWL_VendorRollThree",[select(f"DWL_VendorTriplesBank{i+1}",threes[i*182:(i+1)*182]) for i in range(2)])
    lantern_roll = select("DWL_VendorRollLanternCount",[singles,pairs,triples])
    assert next_id < 0x1000
    stock = list_record(STOCK,template[b"EDID"][:-1].decode("ascii"),USE_ALL,[(oil_roll,1),(lantern_roll,1)])
    hd = make_record(head,[(k,P("fII",version,old_count+len(added),next_id) if k==b"HEDR" else v) for k,v in fields(head)])
    out = [hd]
    for hdr, fids in groups:
        data = b"".join(stock if fid==STOCK else records[fid] for fid in fids)
        if hdr[8:12] == b"LVLI":
            data += b"".join(added.values())
        out.extend([hdr[:4]+P("I",len(data)+24)+hdr[8:],data])
    baked = b"".join(out)
    manifest = validate_roundtrip(baked,head,records)
    return baked, manifest


def validate_roundtrip(baked,old_head,old_records):
    head,groups,recs = parse(baked)
    assert ({k for k in old_records if recs[k] != old_records[k]}) == {STOCK}
    assert [(k,v) for k,v in fields(head) if k!=b"HEDR"] == [(k,v) for k,v in fields(old_head) if k!=b"HEDR"]
    assert recs[OIL][:4] == b"MISC" and U("I",dict(fields(recs[OIL]))[b"DATA"])[0] == 10
    for fid in LANTERNS:
        assert recs[fid][:4]==b"ARMO"
        kws=dict(fields(recs[fid]))[b"KWDA"]
        assert VENDOR_CLOTHING in struct.unpack("<"+"I"*(len(kws)//4),kws)
    _,record_count,next_id = U("fII",dict(fields(head))[b"HEDR"])
    assert record_count==len(recs)+len(groups) and max(recs)&0xFFFFFF==next_id-1 and next_id<=0xFFF
    graph={}
    labels=set()
    for fid,r in recs.items():
        if r[:4]!=b"LVLI":continue
        ff=list(fields(r));fd=dict(ff)
        assert fd[b"EDID"] not in labels
        labels.add(fd[b"EDID"])
        assert fd[b"LVLF"] in (b"\x00",b"\x04") and fd[b"LVLD"]==b"\x00"
        rows=[U("H2xIH2x",v) for k,v in ff if k==b"LVLO"]
        assert 0<len(rows)<=255 and len(rows)==fd[b"LLCT"][0]
        assert len({ref for level,ref,c in rows})==len(rows)
        assert all(level==1 and ref in recs and c>0 for level,ref,c in rows)
        graph[fid]=(fd[b"LVLF"][0],tuple((ref,c) for level,ref,c in rows))

    touched=set()
    max_depth=0
    def check_tree(fid, depth, ancestors=()):
        nonlocal max_depth
        max_depth=max(max_depth,depth)
        assert fid not in ancestors
        if fid not in graph:
            assert fid==OIL or fid in LANTERNS
            return
        touched.add(fid)
        for ref,n in graph[fid][1]:
            assert n==1 or ref==OIL
            check_tree(ref,depth+1,ancestors+(fid,))
    check_tree(STOCK,0)
    assert touched==set(graph)
    assert max_depth==5

    @lru_cache(maxsize=None)
    def expand(fid,n=1):
        # Exhaustively enumerate vanilla flag behavior for same-level native LVLI. These
        # are structural simulations, not an in-game proof of vendor cache behavior.
        if fid not in graph:
            return {((fid,n),):Fraction(1)}
        assert n==1
        flags, entries=graph[fid]
        if not flags & USE_ALL:
            result=Counter()
            for ref, count in entries:
                for value, prob in expand(ref,count).items():
                    result[value]+=prob/len(entries)
            return result
        result={():Fraction(1)}
        for ref,count in entries:
            tmp=Counter()
            for old, op in result.items():
                for new,np in expand(ref,count).items():
                    tmp[tuple(sorted(old+new))]+=op*np
            result=tmp
        return result

    outcomes=expand(STOCK)
    assert sum(outcomes.values())==1
    expected={1:14,2:91,3:364}
    cohorts=Counter()
    for items, prob in outcomes.items():
        assert len(items)==len(set(fid for fid,count in items))
        fuel=dict(items).pop(OIL)
        gear=[fid for fid,count in items if fid!=OIL]
        n=len(gear)
        assert all(count==1 and fid in LANTERNS for fid,count in items if fid!=OIL)
        assert 3<=fuel<=10 and prob==Fraction(1,8*3*expected[n])
        cohorts[(fuel,n)]+=1
    assert cohorts==Counter({(fuel,n):number for fuel in range(3,11) for n,number in expected.items()})
    return {
        "base_esp_sha256": BASE_SHA,
        "esp_sha256": sha256(baked).hexdigest(),
        "vendor_stock_local": "815",
        "new_lists": len(graph)-1,
        "merchantable_lanterns": len(LANTERNS),
        "oil_value": 10,
        "oil_range_inclusive": [3,10],
        "distinct_lantern_count_inclusive": [1,3],
        "gear_subsets_by_size": expected,
        "maximum_entries_per_list": max(len(rows) for flags,rows in graph.values()),
        "resolved_outcomes": len(outcomes),
        "maximum_tree_depth_to_item":max_depth,
        "game_verified": False,
    }


def main():
    a=ArgumentParser()
    a.add_argument("source",type=Path,help="0.8.0 MO2 archive or exact ESP")
    a.add_argument("output",type=Path)
    a.add_argument("--manifest",type=Path)
    args=a.parse_args()
    assert args.source.resolve()!=args.output.resolve()
    if args.source.suffix.lower()==".zip":
        with ZipFile(args.source) as z:
            source=z.read("DynamicWearableLantern.esp")
    else:
        source=args.source.read_bytes()
    binary, manifest=bake(source)
    args.output.write_bytes(binary)
    result=json.dumps(manifest,indent=2)+"\n"
    if args.manifest:args.manifest.write_text(result)
    print(result,end="")


if __name__=="__main__":
    main()
