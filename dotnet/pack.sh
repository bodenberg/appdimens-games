#!/usr/bin/env bash
# Builds the NuGet packages into the given folder, checks what is inside, and uses them from a new project.
set -euo pipefail
here="$(cd "$(dirname "$0")" && pwd)"
mkdir -p "${1:?usage: pack.sh <output folder>}"
out="$(cd "$1" && pwd)"
version="$(sed -n 's:.*<Version>\(.*\)</Version>.*:\1:p' "$here/Package.props")"
work="$(mktemp -d)"
trap 'rm -rf "$work"' EXIT

for id in AppDimens.Games AppDimens.Games.Custom; do
  dotnet pack "$here/$id" -c Release -o "$out" --nologo
  test -f "$out/$id.$version.snupkg"
  python3 - "$out/$id.$version.nupkg" "$id" <<'PY'
import sys, zipfile
path, package = sys.argv[1:]
names = set(zipfile.ZipFile(path).namelist())
frameworks = ["netstandard2.0", "net8.0"] if package == "AppDimens.Games" else ["netstandard2.1", "net8.0"]
wanted = ["LICENSE", "README.md"] + [f"lib/{f}/{package}.{e}" for f in frameworks for e in ("dll", "xml")]
missing = [w for w in wanted if w not in names]
if package == "AppDimens.Games" and not any(n.startswith("licenses/") for n in names):
    missing.append("licenses/")
sys.exit(f"{path} lacks {missing}" if missing else 0)
PY
done

# A project that only knows the packages, with the code of their READMEs. Its own package cache, or an older build of the
# same version would be used.
cat > "$work/nuget.config" <<XML
<configuration><packageSources><clear/><add key="local" value="$out"/></packageSources></configuration>
XML
cat > "$work/consumer.csproj" <<XML
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup><OutputType>Exe</OutputType><TargetFramework>net8.0</TargetFramework></PropertyGroup>
  <ItemGroup>
    <PackageReference Include="AppDimens.Games" Version="[$version]" />
    <PackageReference Include="AppDimens.Games.Custom" Version="[$version]" />
  </ItemGroup>
</Project>
XML
cat > "$work/Program.cs" <<'CS'
using System;
using AppDimens.Games;
using AppDimensGames.Custom;

float width = 3840, height = 2160, scale = 2;
var window = new FollowedWindow(() => new WindowReading(width, height, scale, 192f));
if (!window.Follow() || window.Follow()) throw new Exception("the window is not followed");
AppDimensGames.Screen.Update(width / scale, height / scale, 160f * scale);
var hud = CustomGames.CustomScaleStrategy(s => s.Clamp(s.Width / 360f, 0.85f, 1.8f));

Check("sdp", 64f.Sdp(), 128f);                                   // 64 px at 1080p is 128 px at 4K
Check("custom, code", 64f.CdpPx(hud), 64f * 1.8f * scale);
Check("custom, text", 24f.CdpPx("base * pow(sw / 360, 0.8)"), 24f * MathF.Pow(3f, 0.8f) * scale);
if (64f.ASdp() <= 0 || 24f.FTSdp() <= 0) throw new Exception("tokens");
Console.WriteLine("packages: OK");

static void Check(string what, float value, float expected)
{
    if (MathF.Abs(value - expected) > 0.01f) throw new Exception($"{what}: {value}, expected {expected}");
}
CS
NUGET_PACKAGES="$work/packages" dotnet run --project "$work"
