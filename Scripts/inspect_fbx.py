#!/usr/bin/env python3
"""Read binary FBX metadata without executing archive content or requiring Autodesk SDK."""
import argparse
import array
from collections import Counter
import json
from pathlib import Path
import struct
import zlib

def inspect(path):
    data = Path(path).read_bytes()
    if not data.startswith(b"Kaydara FBX Binary"):
        return {"file": str(path), "binary": False, "note": "Inspect ASCII FBX in the editor."}
    version = struct.unpack_from("<I", data, 23)[0]
    header, size = ("<QQQB", 25) if version >= 7500 else ("<IIIB", 13)
    counts = Counter(); markers = []; geometry = []
    def properties(start, number, node_name):
        values = []; offset = start
        for _ in range(number):
            code = chr(data[offset]); offset += 1
            scalar = {"Y": ("<h",2), "C": ("<?",1), "I": ("<i",4), "F": ("<f",4), "D": ("<d",8), "L": ("<q",8)}
            if code in scalar:
                fmt, count = scalar[code]; values.append(struct.unpack_from(fmt,data,offset)[0]); offset += count
            elif code in ("S","R"):
                length = struct.unpack_from("<I",data,offset)[0]; offset += 4
                values.append(data[offset:offset+length].decode("utf-8",errors="replace") if code == "S" else "<bytes>"); offset += length
            elif code in "fdlibc":
                length, encoding, compressed = struct.unpack_from("<III",data,offset); offset += 12
                raw = data[offset:offset+compressed]; offset += compressed
                if node_name == "Vertices": geometry.append({"vertices": length//3})
                if node_name == "PolygonVertexIndex":
                    raw = zlib.decompress(raw) if encoding else raw
                    indices = array.array("i"); indices.frombytes(raw)
                    triangles=0; corners=0; polygons=0
                    for index in indices:
                        corners += 1
                        if index < 0:
                            triangles += max(0,corners-2); polygons += 1; corners=0
                    geometry.append({"polygons": polygons,"triangles": triangles})
                values.append({"array":code,"length":length})
            else: raise ValueError(f"Unknown FBX property type {code!r}")
        return values
    def nodes(start, stop):
        offset = start
        while offset + size <= stop:
            end, number, property_bytes, name_length = struct.unpack_from(header,data,offset)
            if end == 0: break
            if not offset < end <= len(data): raise ValueError("Invalid FBX node boundary")
            name_start = offset + size
            name = data[name_start:name_start+name_length].decode("utf-8",errors="replace")
            prop_start = name_start + name_length
            values = properties(prop_start,number,name)
            counts[name] += 1
            if name in {"Deformer","Model","NodeAttribute","AnimationStack"}:
                if name == "Deformer" or any(isinstance(value,str) and value in {"LimbNode","Skeleton"} for value in values):
                    markers.append({"node":name,"properties":values[:4]})
            child_start=prop_start+property_bytes
            if child_start < end: nodes(child_start,end)
            offset=end
    nodes(27,len(data))
    return {"file":str(path),"binary":True,"version":version,"geometry":geometry,
            "mesh_count":counts["Geometry"],"animation_stacks":counts["AnimationStack"],
            "deformers":counts["Deformer"],"skeleton_markers":markers,
            "has_skin":any("Skin" in marker["properties"] for marker in markers)}

if __name__ == "__main__":
    parser=argparse.ArgumentParser(); parser.add_argument("files",nargs="+",type=Path)
    for file in parser.parse_args().files: print(json.dumps(inspect(file),ensure_ascii=False,indent=2))
