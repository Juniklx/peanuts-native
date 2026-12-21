"""Check the fork APK against the release catalog of the checked-out base."""
import io
from pathlib import Path
import re
import sys
import zipfile


def check(path, root):
    titles = (root / "peanuts/release-titles.txt").read_text().splitlines()
    expected = {t.strip() for t in titles if t.strip() and not t.startswith("#")}
    props = (root / "android/app/gradle.properties").read_text()
    games = re.search(r"^nxGames=(.+)$", props, re.M).group(1).strip().split(",")
    if len(expected) < 2 or set(games) != expected or len(games) != len(expected):
        raise ValueError("Gradle catalog differs from release-titles.txt")
    with zipfile.ZipFile(path) as apk:
        profiles = {m[1] for name in apk.namelist()
                    if (m := re.fullmatch(r"assets/profiles/([A-F0-9]{16})\.profile\.bin", name))}
        if profiles != expected:
            raise ValueError(f"APK catalog mismatch: {profiles ^ expected}")
        dex = b"".join(apk.read(name) for name in apk.namelist() if name.endswith(".dex"))
        with zipfile.ZipFile(io.BytesIO(apk.read("assets/pack/tools.zip"))) as tools:
            for title in sorted(expected):
                profile = apk.read(f"assets/profiles/{title}.profile.bin")
                if title.encode() not in profile or title.encode() not in dex:
                    raise ValueError(f"Missing runtime or launcher entry for {title}")
                if not tools.read(f"dm/games/{title}/game.tsv").strip():
                    raise ValueError(f"Missing bundled game configuration for {title}")
    print(f"Verified {len(expected)} launcher IDs, profiles and bundled game configurations")


if __name__ == "__main__":
    check(sys.argv[1], Path(sys.argv[2]))
