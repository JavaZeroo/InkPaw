"""Render the README artwork from native InkPaw frames on Windows.

From the repository root, run python tools/showcase.py. Optionally add
--compare path/to/v1.12.1/src to export the half-speed GIF and movie.
Requires MinGW-w64 and FFmpeg in PATH (or set the FFMPEG variable).
"""
import argparse
import os
import subprocess as sp
from pathlib import Path

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--compare", type=Path)
args = parser.parse_args()
ffmpeg = os.getenv("FFMPEG", "ffmpeg")
work = Path("build/showcase")
media = Path("docs/media")
for p in (work, media):
    p.mkdir(parents=True, exist_ok=True)

flags = ("-std=c++17 -O3 -ffast-math -static -s -Wall -Wextra -Wno-missing-field-initializers "
         "-DNOMINMAX -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -finput-charset=UTF-8").split()
libs = "-lgdiplus -lgdi32 -luser32 -lshell32 -lshcore -lole32 -luuid -lwinmm -ldwmapi -ladvapi32".split()


def compile_demo(src, baseline=False):
    exe = work / ("before.exe" if baseline else "current.exe")
    extra = ["-DINKPAW_BASELINE"] if baseline else []
    sp.run(["g++", *flags, *extra, "-I" + str(src), "tools/showcase.cpp", "-o", exe, *libs], check=True)
    return exe


def encode(program, scene, size, fps, dest, options):
    with sp.Popen([program, str(scene)], stdout=sp.PIPE) as render:
        sp.run([ffmpeg, "-loglevel", "error", "-y", "-f", "rawvideo", "-pix_fmt", "bgra",
                "-s", size, "-framerate", str(fps), "-i", "pipe:0", *options, "-an", dest],
               stdin=render.stdout, check=True)
        render.stdout.close()
        if render.wait():
            raise SystemExit("Renderer failed on scene " + str(scene))
    print(dest, dest.stat().st_size, "bytes")


current = compile_demo("src")
palette = ("split[image][copy];[copy]palettegen=stats_mode=full[pal];"
           "[image][pal]paletteuse=dither=none:diff_mode=rectangle")
for i, name in enumerate(["inkpaw", "back-tap", "typing", "shortcuts"]):
    encode(current, i, "1088x320" if i == 0 else "384x268", 30, media / (name + ".gif"),
           ["-vf", palette, "-loop", "0"])
encode(current, 4, "1080x190", 1, media / "pets.png", ["-frames:v", "1", "-vf", "format=rgb24"])

if args.compare:
    if not (args.compare / "application.hpp").is_file() or args.compare.resolve() == Path("src").resolve():
        raise SystemExit("Pass the src directory from tag v1.12.1.")
    old = compile_demo(args.compare, True)
    movies = []
    for exe in (old, current):
        part = exe.with_suffix(".mkv")
        encode(exe, 5, "560x464", 60, part, ["-c:v", "ffv1", "-pix_fmt", "bgr0"])
        movies.extend(["-i", part])
    movie = work / "InkPaw-1.12.2-back-tap.mp4"
    sp.run([ffmpeg, "-v", "error", "-y", *movies, "-filter_complex",
            "hstack,scale=out_color_matrix=bt709,format=yuv420p",
            "-c:v", "libx264", "-crf", "15", "-preset", "fast", "-color_primaries", "bt709",
            "-color_trc", "bt709", "-colorspace", "bt709", "-movflags", "+faststart", "-an", movie], check=True)
    print(movie, movie.stat().st_size, "bytes")
    # Feed the lossless native renders to the GIF encoder as well. Each
    # 1.2 second input sequence plays for 2.4 seconds in both formats.
    comparison = media / "back-tap-compare.gif"
    sp.run([ffmpeg, "-v", "error", "-y", *movies, "-filter_complex",
            "hstack,fps=25,scale=840:348:flags=lanczos," + palette,
            "-loop", "0", "-an", comparison], check=True)
    print(comparison, comparison.stat().st_size, "bytes")
