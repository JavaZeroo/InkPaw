"""Render the README artwork from native InkPaw frames on Windows.

From the repository root, run python tools/showcase.py. Optionally add
--compare path/to/v1.14.0/src to export the comparison GIF and movie.
Requires MinGW-w64 and FFmpeg in PATH (or set the FFMPEG variable).
"""
import argparse
import os
import subprocess as sp
import sys
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--compare", type=Path)
args = parser.parse_args()
ffmpeg = os.getenv("FFMPEG", "ffmpeg")
work = Path("build/showcase-115")
media = Path("docs/media")
for p in (work, media):
    p.mkdir(parents=True, exist_ok=True)

flags = ("-std=c++17 -O3 -ffast-math -static -s -Wall -Wextra -Wno-missing-field-initializers "
         "-DNOMINMAX -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -finput-charset=UTF-8").split()
libs = "-lgdiplus -lgdi32 -luser32 -lshell32 -lshcore -lole32 -luuid -lwinmm -ldwmapi -ladvapi32 -lcomdlg32 -lversion".split()


def encode(program, scene, size, fps, dest, options):
    with sp.Popen([program, str(scene)], stdout=sp.PIPE) as render:
        sp.run([ffmpeg, "-loglevel", "error", "-y", "-f", "rawvideo", "-pix_fmt", "bgra",
                "-s", size, "-framerate", str(fps), "-i", "pipe:0", *options, "-an", dest],
               stdin=render.stdout, check=True)
        render.stdout.close()
        if render.wait():
            raise SystemExit("Renderer failed on scene " + str(scene))
    print(dest, dest.stat().st_size, "bytes")


current = work / "current.exe"
sp.run(["g++", *flags, "-Isrc", "tools/showcase.cpp", "-o", current, *libs], check=True)
palette = ("split[image][copy];[copy]palettegen=stats_mode=full[pal];"
           "[image][pal]paletteuse=dither=none:diff_mode=rectangle")
for i, name in enumerate(["inkpaw", "dragging", "typing", "shortcuts"]):
    encode(current, i, "1088x320" if i == 0 else "384x268", 30, media / (name + ".gif"),
           ["-vf", palette, "-loop", "0"])
encode(current, 4, "1080x190", 1, media / "pets.png", ["-frames:v", "1", "-vf", "format=rgb24"])

if args.compare:
    sp.run([sys.executable, "tools/pull-film.py", args.compare,
            work / "InkPaw-1.15.0-compare.mp4", "--gif", media / "pull-compare.gif"], check=True)
