#!/bin/sh
# Opens every screen of the release sample (shrunk by R8) on the connected device and fails if one crashes.
# It proves that apps can shrink the libraries without extra rules, and that they run with a newer Compose than the one
# they were compiled with. Usage, from android/: ./gradlew :sample:assembleRelease && sh sample/smoke-release.sh
set -eu
app=com.example.appdimens.games.sample
adb install -r "$(ls sample/build/outputs/apk/release/*.apk | head -1)"
adb logcat -b crash -c
open() {
  adb shell am start -W -n "$app/.$1" $2 >/dev/null
  sleep 3
  [ -n "$(adb shell pidof $app)" ] && [ -z "$(adb logcat -b crash -d | grep "$app" || true)" ] || {
    echo "::error::the release build crashed in $1 $2"
    adb logcat -b crash -d | head -40
    exit 1
  }
  echo "ok $1 $2"
}
open MainActivity ""
for page in STRATEGIES CUSTOM RESIZE UNITS TEXT SCREEN; do adb shell am force-stop $app; open ShowcaseActivity "--es page $page"; done
for a in UpscalingActivity ComposeGameActivity GlGameActivity SurfaceGameActivity; do adb shell am force-stop $app; open $a ""; done
