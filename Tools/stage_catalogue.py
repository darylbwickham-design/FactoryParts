"""Select recovered Factory Parts sources and their package dependencies."""

import csv
import hashlib
import json
from pathlib import Path
import shutil
import sys

MODULE = Path(__file__).resolve().parents[1]
READY = MODULE.parents[1] / "Recovered-821/Ready"
MOUNT = "/FactoryParts/Works/"


def stage(destination):
    with (READY / "catalogue.csv").open(encoding="utf-8-sig", newline="") as stream:
        records = {row["name"]: row for row in csv.DictReader(stream)}
    roots = json.loads((MODULE / "parts.json").read_text(encoding="utf-8"))
    if len({name.casefold() for name in roots}) != len(roots):
        raise ValueError("Duplicate part ID")
    keys = {asset: key for key, asset in roots.items()}
    selected = {}
    pending = list(keys)
    while pending:
        name = pending.pop()
        if name in selected:
            continue
        record = records[name]
        if record["target_object"] != f"{MOUNT}{name}.{name}":
            raise ValueError(f"Unexpected package mapping for {name}")
        dependencies = [
            dependency.removeprefix(MOUNT)
            for dependency in record["dependencies"].split(" | ") if dependency
        ]
        source = READY / "Mods/FactoryParts/Content/Works" / f"{name}.uasset"
        if hashlib.sha256(source.read_bytes()).hexdigest() != record["sha256"]:
            raise ValueError(f"Recovered source changed: {source}")
        target = destination / "Content/Works" / source.name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source, target)
        selected[name] = {
            "id": keys.get(name, "FactoryParts.Resource." + name),
            "path": record["target_object"],
            "requires": dependencies,
            "sourceSHA256": record["sha256"],
            "sourceChunk": record["selected_chunk"],
            "sourceContainer": record["container"],
        }
        pending.extend(dependencies)
    metadata = destination / "Developer"
    metadata.mkdir(exist_ok=True)
    (metadata / "part-sources.json").write_text(
        json.dumps(selected, sort_keys=True, indent=2) + "\n", encoding="utf-8"
    )


if __name__ == "__main__":
    stage(Path(sys.argv[1]).resolve())
