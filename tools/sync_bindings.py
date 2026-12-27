"""Copies the single sources of truth into every binding (run after editing them).

  native/include/appdimens/{appdimens.h,appdimens_custom.h,games.h,graphics.h,adapters.h} → Unreal ThirdParty
  dotnet/AppDimens.Games/{Core,Games}.cs  → Unity package Runtime/Core
  native/tests/{golden,graphics-golden}.json       → Godot tests
  LICENSE                                          → every folder that users copy or install on its own
It also writes the .meta files of the Unity package: Unity ignores a file without one in a package installed from git.
Use --check in CI to fail when a copy is stale.
"""
import filecmp
import hashlib
import os
import shutil
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PAIRS = [
    ("native/include/appdimens/appdimens.h", "engines/unreal/AppDimens/Source/AppDimens/ThirdParty/appdimens/appdimens.h"),
    ("native/include/appdimens/appdimens_custom.h", "engines/unreal/AppDimens/Source/AppDimens/ThirdParty/appdimens/appdimens_custom.h"),
    ("native/include/appdimens/games.h", "engines/unreal/AppDimens/Source/AppDimens/ThirdParty/appdimens/games.h"),
    ("native/include/appdimens/graphics.h", "engines/unreal/AppDimens/Source/AppDimens/ThirdParty/appdimens/graphics.h"),
    ("native/include/appdimens/adapters.h", "engines/unreal/AppDimens/Source/AppDimens/ThirdParty/appdimens/adapters.h"),
    ("dotnet/AppDimens.Games/Core.cs", "engines/unity/com.bodenberg.appdimens.games/Runtime/Core/Core.cs"),
    ("dotnet/AppDimens.Games/Tokens.cs", "engines/unity/com.bodenberg.appdimens.games/Runtime/Core/Tokens.cs"),
    ("dotnet/AppDimens.Games/Games.cs", "engines/unity/com.bodenberg.appdimens.games/Runtime/Core/Games.cs"),
    ("dotnet/AppDimens.Games/Graphics.cs", "engines/unity/com.bodenberg.appdimens.games/Runtime/Core/Graphics.cs"),
    ("native/tests/golden.json", "engines/godot/tests/golden.json"),
    ("native/tests/graphics-golden.json", "engines/godot/tests/graphics-golden.json"),
    ("LICENSE", "engines/unity/com.bodenberg.appdimens.games/LICENSE.md"),
    ("LICENSE", "engines/godot/addons/appdimens/LICENSE"),
    ("LICENSE", "engines/unreal/AppDimens/LICENSE"),
    ("LICENSE", "dotnet/dropin/AppDimensGames/LICENSE"),
    ("LICENSE", "native/LICENSE"),
]
# Folder of each Unity package: the prefix of its guids.
UNITY = {"engines/unity/com.bodenberg.appdimens.games": "com.bodenberg.appdimens.games", "dotnet/dropin/AppDimensGames": "com.bodenberg.appdimens.games.custom"}
IMPORTERS = {".cs": "MonoImporter", ".asmdef": "AssemblyDefinitionImporter", ".md": "TextScriptImporter", "": "DefaultImporter"}


def unity_metas(root, prefix):
    """(path, text) of the .meta of every folder and file of a package, except hidden ones (Samples~)."""
    for folder, folders, files in os.walk(os.path.join(ROOT, root)):
        folders[:] = sorted(f for f in folders if not f.endswith("~") and not f.startswith("."))
        for name in folders + sorted(f for f in files if not f.endswith(".meta") and not f.startswith(".")):
            path = os.path.relpath(os.path.join(folder, name), os.path.join(ROOT, root)).replace(os.sep, "/")
            # The guid is how scenes and prefabs refer to a script: it depends on the path only and must never change.
            guid = hashlib.md5((prefix + "/" + path).encode()).hexdigest()
            is_folder = name in folders
            kind = "DefaultImporter" if is_folder else "PackageManifestImporter" if name == "package.json" else IMPORTERS[os.path.splitext(name)[1]]
            yield path + ".meta", "fileFormatVersion: 2\nguid: %s\n%s%s:\n  externalObjects: {}\n  userData: \n  assetBundleName: \n  assetBundleVariant: \n" % (
                guid, "folderAsset: yes\n" if is_folder else "", kind)


check = "--check" in sys.argv
stale = []
for src, dst in PAIRS:
    s, d = os.path.join(ROOT, src), os.path.join(ROOT, dst)
    if os.path.exists(d) and filecmp.cmp(s, d, shallow=False):
        continue
    if check:
        stale.append(dst)
    else:
        os.makedirs(os.path.dirname(d), exist_ok=True)
        shutil.copyfile(s, d)
        print("synced", dst)
for root, prefix in UNITY.items():
    metas = dict(unity_metas(root, prefix))
    for path, text in metas.items():
        full = os.path.join(ROOT, root, path)
        if os.path.exists(full) and open(full, encoding="utf8").read() == text:
            continue
        if check:
            stale.append(root + "/" + path)
        else:
            with open(full, "w", encoding="utf8", newline="\n") as f:
                f.write(text)
            print("wrote", root + "/" + path)
    for folder, _, files in os.walk(os.path.join(ROOT, root)):
        for name in files:
            full = os.path.join(folder, name)
            if name.endswith(".meta") and os.path.relpath(full, os.path.join(ROOT, root)).replace(os.sep, "/") not in metas:
                if check:
                    stale.append(os.path.relpath(full, ROOT) + " (its file is gone)")
                else:
                    os.remove(full)
if stale:
    print("stale copies:\n  " + "\n  ".join(stale))
    sys.exit(1)
print("engine copies in sync")
