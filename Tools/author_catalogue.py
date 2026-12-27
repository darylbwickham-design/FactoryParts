"""Author the catalogue in the private SDK using Unreal's editor Python."""

import json
from pathlib import Path
import unreal as ue

ASSET_ROOT = "/FactoryParts"
PLUGIN = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())) / "Mods/FactoryParts"


def main():
    records = json.loads((PLUGIN / "Developer/part-sources.json").read_text(encoding="utf-8"))
    registry = ue.AssetRegistryHelpers.get_asset_registry()
    registry.scan_paths_synchronous([f"{ASSET_ROOT}/Works"], True)
    options = ue.AssetRegistryDependencyOptions(
        include_soft_package_references=True, include_hard_package_references=True,
        include_searchable_names=False, include_soft_management_references=False,
        include_hard_management_references=False,
    )
    references = {}
    existing = ue.EditorAssetLibrary.does_asset_exist(f"{ASSET_ROOT}/Catalogue")
    if existing:
        catalogue = ue.EditorAssetLibrary.load_asset(f"{ASSET_ROOT}/Catalogue")
    else:
        catalogue = ue.AssetToolsHelpers.get_asset_tools().create_asset(
            "Catalogue", ASSET_ROOT, ue.FactoryPartCatalogue, ue.DataAssetFactory()
        )
    if catalogue is None:
        raise RuntimeError("Could not author the Parts catalogue")
    catalogue.set_editor_property("provider", "FactoryParts")
    parts = []
    probe = ue.new_object(ue.StaticMeshComponent)
    for record in records.values():
        asset = ue.EditorAssetLibrary.load_asset(record["path"])
        if asset is None:
            raise RuntimeError(f"Missing authoring asset: {record['path']}")
        package = record["path"].split(".")[0]
        actual = {str(item) for item in registry.get_dependencies(package, options) or []}
        expected = {f"{ASSET_ROOT}/Works/{key}" for key in record["requires"]}
        if {item for item in actual if not item.startswith(("/Engine/", "/Script/"))} != expected:
            raise RuntimeError(f"Unresolved or unowned dependency for {package}: {actual} vs {expected}")
        references[package] = sorted(actual)
        part = ue.FactoryPart()
        part.set_editor_property("id", record["id"])
        part.set_editor_property("variant", "standard")
        part.set_editor_property("asset", asset)
        part.set_editor_property("required_parts", [records[key]["id"] for key in record["requires"]])
        part.set_editor_property("source_sha256", record["sourceSHA256"])
        part.set_editor_property("redistribution", "The owner permits use of the original Factory Parts artwork. See README.md.")
        if isinstance(asset, ue.StaticMesh):
            bounds = asset.get_bounding_box()
            part.set_editor_property("local_bounds", bounds)
            part.set_editor_property("lod_count", asset.get_num_lods())
            part.set_editor_property("material_slots", [
                material.get_editor_property("material_slot_name")
                for material in asset.get_editor_property("static_materials")
            ])
            body_setup = asset.get_editor_property("body_setup")
            if body_setup:
                part.set_editor_property("collision_profile", body_setup.get_editor_property("default_instance").get_editor_property("collision_profile_name"))
            sockets = []
            probe.set_static_mesh(asset)
            for socket in probe.get_all_socket_names():
                frame = ue.FactoryPartSocket()
                frame.set_editor_property("id", socket)
                frame.set_editor_property("frame", probe.get_socket_transform(
                    socket, ue.RelativeTransformSpace.RTS_COMPONENT
                ))
                sockets.append(frame)
            part.set_editor_property("sockets", sockets)
        parts.append(part)
    catalogue.set_editor_property("parts", parts)
    if not ue.EditorAssetLibrary.save_loaded_asset(catalogue, only_if_is_dirty=False):
        raise RuntimeError("Could not save the Parts catalogue")
    registry.scan_paths_synchronous([ASSET_ROOT], True)
    dependencies = {str(item) for item in registry.get_dependencies(f"{ASSET_ROOT}/Catalogue", options) or []}
    if set(references) != {item for item in dependencies if item.startswith(f"{ASSET_ROOT}/Works/")}:
        raise RuntimeError("The catalogue does not serialize a reference to every selected package")
    references[f"{ASSET_ROOT}/Catalogue"] = sorted(dependencies)
    (PLUGIN / "Developer/editor-references.json").write_text(
        json.dumps(references, indent=2, sort_keys=True) + "\n", encoding="utf-8"
    )
    ue.log(f"Factory Parts catalogue authored with {len(parts)} entries")


main()
