#!/usr/bin/env python3
"""Build the ux0:data/FTLMV/ folder for FTL Vita MV from your own copy of FTL and the mod's files.

    python tools/make_mv_data.py --ftl-dir "<FTL install folder>" --mods-dir <folder with the mod zips>
        --ftlman <path to ftlman> [--out out/FTLMV]

It works on a copy of ftl.dat: your FTL install is only read. Nothing it produces may be redistributed
(it holds the game's and the mod's files).

Needs: Python 3 with Pillow and numpy, a C compiler (gcc / clang, or set CC), ftlman
(https://github.com/afishhh/ftlman/releases) and, in --mods-dir, the two Multiverse 5.5.1 downloads:
the "Assets Patch above Data" zip and the "Data" zip.
"""
import argparse
import glob
import os
import shutil
import subprocess
import sys
import tempfile


def fail(msg):
    sys.exit("error: " + msg)


def one(folder, pattern, what):
    found = sorted(glob.glob(os.path.join(glob.escape(folder), pattern)))
    if not found:
        fail("%s not found in %s (looked for %s)" % (what, folder, pattern))
    return os.path.abspath(found[-1])  # the newest version by name


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--ftl-dir", required=True, help="folder with ftl.dat and FTLGame.exe")
    ap.add_argument("--mods-dir", required=True, help="folder with the Multiverse zips")
    ap.add_argument("--ftlman", required=True, help="ftlman executable")
    ap.add_argument("--out", default=os.path.join("out", "FTLMV"))
    a = ap.parse_args()

    tools = os.path.dirname(os.path.abspath(__file__))
    exe = os.path.join(a.ftl_dir, "FTLGame.exe")
    dat = os.path.join(a.ftl_dir, "ftl.dat")
    if os.path.isfile(dat + ".vanilla"):  # the install is already modded: start from the untouched copy
        dat += ".vanilla"
    for path in (dat, exe, a.ftlman):
        if not os.path.isfile(path):
            fail("no such file: " + path)
    try:
        import numpy  # noqa: F401
        import PIL  # noqa: F401
    except ImportError as e:
        fail("missing Python package: %s (pip install pillow numpy)" % e.name)
    if not (os.environ.get("CC") or any(shutil.which(c) for c in ("cc", "gcc", "clang"))):
        fail("no C compiler found (install gcc or clang, or set CC)")
    mods = [one(a.mods_dir, "*Assets*Patch*.zip", "the Multiverse assets zip"),
            one(a.mods_dir, "Multiverse*-*.Data.zip", "the Multiverse data zip")]
    if "Assets" in os.path.basename(mods[1]):
        fail("the data zip was not found, only the assets one")

    os.makedirs(a.out, exist_ok=True)
    if shutil.disk_usage(a.out).free < 3 * 1024 ** 3:
        fail("needs about 3 GB free in " + a.out)

    with tempfile.TemporaryDirectory(dir=a.out) as work:
        print("1/3 copying the game data")
        shutil.copyfile(dat, os.path.join(work, "ftl.dat"))
        shutil.copyfile(exe, os.path.join(work, "FTLGame.exe"))
        print("2/3 applying " + ", ".join(os.path.basename(m) for m in mods))
        if subprocess.call([os.path.abspath(a.ftlman), "patch", "-d", os.path.abspath(work)] + mods):
            fail("ftlman failed")
        print("3/3 converting for the Vita (takes several minutes)")
        pak = os.path.join(a.out, "FTLPSP.PAK")
        report = os.path.join(a.out, "FTLPSP.PAK_report.json")  # written only when the PAK is complete
        for old in (report, pak + ".part"):
            if os.path.exists(old):
                os.remove(old)
        code = subprocess.call([sys.executable, os.path.join(tools, "convert.py"), "--hd",
                                "--ftl-dat", os.path.join(work, "ftl.dat"),
                                "--game-exe", os.path.join(work, "FTLGame.exe"), "--out", pak + ".part"])
        if not (os.path.exists(report) and os.path.exists(pak + ".part")):
            fail("the conversion failed")
        if code:  # a few of the mod's files can't be converted; the game runs without them
            print("warning: some files were skipped, see " + report)
        os.replace(pak + ".part", pak)
    shutil.copyfile(exe, os.path.join(a.out, "FTLGame.exe"))
    print("\nDone. Copy FTLPSP.PAK and FTLGame.exe from %s to ux0:data/FTLMV/ on the Vita." % os.path.abspath(a.out))


if __name__ == "__main__":
    main()
