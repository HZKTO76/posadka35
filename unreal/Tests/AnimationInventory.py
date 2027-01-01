"""Read-only inventory. Run from unreal/ or via UE 5.6's Python console after startup."""
import hashlib
import json
from pathlib import Path
import re
import struct
import sys
import zipfile

KINDS = {
    "Skeleton", "SkeletalMesh", "AnimBlueprint", "AnimSequence", "AnimMontage",
    "AnimComposite", "BlendSpace", "BlendSpace1D", "AimOffsetBlendSpace",
    "ControlRigBlueprint", "IKRigDefinition", "IKRetargeter", "PoseAsset",
    "PoseSearchDatabase", "PoseSearchSchema", "PhysicsAsset", "LevelSequence",
}
SOURCE = {".fbx", ".bvh", ".glb", ".gltf", ".uasset", ".umap", ".usd", ".usda", ".usdc"}
ISSUE = re.compile(r"(?:warning|error|fatal|ensure condition failed)", re.I)
RELATED = re.compile(r"anim|skelet|retarget|blendspace|control.?rig|montage|foot.?ik|hero\.gait|\.rig\b|сустав|персонаж|походк", re.I)


def registry(ue):
    if not ue:
        return None
    ar = ue.AssetRegistryHelpers.get_asset_registry()
    ar.search_all_assets(True)
    assets = ar.get_assets_by_path("/Game", recursive=True, include_only_on_disk_assets=True)
    if assets is None:
        raise RuntimeError("Asset Registry did not return /Game")
    found = {}
    for row in assets:
        kind = str(row.asset_class_path.asset_name)
        if kind in KINDS:
            found.setdefault(kind, []).append(str(row.package_name))
    return {name: sorted(items) for name, items in sorted(found.items())}


def audit(project, archives, ue=None):
    config = json.loads((project / "Posadka35.uproject").read_text(encoding="utf-8-sig"))
    content = project / "Content"
    files = sorted(str(f.relative_to(content)) for f in content.rglob("*")
                   if f.suffix.lower() in SOURCE and f.is_file())
    result = dict(engine=config["EngineAssociation"], platforms=config["TargetPlatforms"],
                  content_packages=len(files), sources=[f for f in files if not f.endswith(".uasset")],
                  registry=registry(ue), archives=0, packaged_sources=[], gait=None, logs=0, issues=[])
    manifest = archives / "library.json"
    if manifest.exists():
        for name, digest in json.loads(manifest.read_text(encoding="utf-8-sig")).items():
            if not re.fullmatch(r"[a-z]+-[0-9]+\.zip", name):
                raise ValueError(name)
            path = archives / name
            check = hashlib.sha256()
            with path.open("rb") as stream:
                for part in iter(lambda: stream.read(1024*1024), b""):
                    check.update(part)
            if check.hexdigest() != digest:
                raise ValueError(f"Invalid archive {name}")
            with zipfile.ZipFile(path) as pack:
                result["archives"] += 1
                for item in pack.namelist():
                    if Path(item).suffix.lower() in SOURCE:
                        result["packaged_sources"].append([name, item])
                    if item.endswith("runtime/hero.gait"):
                        with pack.open(item) as stream:
                            header = stream.read(32)
                        magic, version, bones, idle, stride, steering, period, states = struct.unpack("<4s7I", header)
                        if magic != b"P35G":
                            raise ValueError(item)
                        result["gait"] = dict(version=version, bones=bones, idle=idle, stride=stride,
                                              steering=steering, period=period, states=states,
                                              poses=states*(idle+2*stride)+steering)
    for log in (project / "Saved" / "Logs").glob("*.log"):
        result["logs"] += 1
        with log.open(encoding="utf-8-sig", errors="replace") as stream:
            for number, line in enumerate(stream, 1):
                if ISSUE.search(line) and RELATED.search(line):
                    result["issues"].append([log.name, number, line.rstrip()[:360]])
    return result


if __name__ == "__main__":
    root = Path(__file__).resolve().parents[1]
    try:
        import unreal
    except ModuleNotFoundError:
        unreal = None
    if not hasattr(unreal, "AssetRegistryHelpers"):
        unreal = None
    library = root / "SourceData"
    if not unreal and len(sys.argv) > 1:
        library = Path(sys.argv[1])
    text = json.dumps(audit(root, library, unreal), ensure_ascii=False, indent=2)
    if unreal:
        target = root / "Saved" / "AnimationAudit.json"
        target.parent.mkdir(exist_ok=True)
        target.write_text(text + "\n", encoding="utf-8")
        print(target)
    else:
        print(text)
