"""Render the silent 1.13.0 versus 1.14 replay with local sources only.

Run from the root using a MinGW-w64 C++17 compiler and FFmpeg with libx264.
Pass the old src directory as argument 1, optionally an .mp4 output path
and a .gif path for the first two scenes. Defaults to build/v113/src.
"""
import os
import subprocess as sp
import sys
from pathlib import Path

src = Path(sys.argv[1] if len(sys.argv) >= 2 else "build/v113/src").resolve()
out = Path(sys.argv[2] if len(sys.argv) >= 3 else "build/InkPaw-1.14.0-compare.mp4")
gif = Path(sys.argv[3]) if len(sys.argv) >= 4 else None
if not (src / "application.hpp").is_file() or src == Path("src").resolve():
    raise SystemExit("Please pass the 1.13.0 source directory containing application.hpp")
ffmpeg = os.getenv("FFMPEG") or next(Path("build/video-runtime/imageio_ffmpeg/binaries").glob("ffmpeg-*.exe"), "ffmpeg")
work = Path("build/film-114")
work.mkdir(exist_ok=True, parents=True)
before = work / "film113.exe"
after = work / "film114.exe"
flags = ("-std=c++17 -O3 -ffast-math -static -s -Wall -Wextra -Wno-missing-field-initializers "
         "-DNOMINMAX -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -finput-charset=UTF-8").split()
libs = "-lgdiplus -lgdi32 -luser32 -lshell32 -lshcore -lole32 -luuid -lwinmm -ldwmapi -ladvapi32".split()
for program, includes in [(before, ["-I" + str(src)]), (after, ["-DSECOND","-Isrc"])]:
    sp.run(["g++", *flags, *includes, "tools/interaction-film.cpp", "-o", program, *libs], check=True)
out.parent.mkdir(exist_ok=True, parents=True)
movie = "scale=out_color_matrix=bt709,format=yuv420p"
filters = ["-vf", movie]
extra = []
if gif:
    # Split the native frames before video compression for crisp lettering.
    gif.parent.mkdir(exist_ok=True, parents=True)
    graph = (f"[0:v]split[video][clip];[video]{movie}[movie];"
             "[clip]trim=end_frame=480,fps=25,crop=1216:484:32:135,"
             "scale=912:363:flags=lanczos,split[frames][colors];"
             "[colors]palettegen=stats_mode=full[pal];"
             "[frames][pal]paletteuse=dither=none:diff_mode=rectangle[gif]")
    filters = ["-filter_complex", graph, "-map", "[movie]"]
    extra = ["-map", "[gif]", "-loop", "0", "-an", gif]
with sp.Popen([before.resolve()], stdout=sp.PIPE, cwd=work) as baseline, \
        sp.Popen([after.resolve()], stdin=baseline.stdout, stdout=sp.PIPE, cwd=work) as renderer:
    baseline.stdout.close()
    result = sp.run([ffmpeg, "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "bgra", "-s", "1280x720",
                     "-framerate", "60", "-i", "pipe:0", *filters,
                     "-c:v", "libx264", "-threads", "4", "-color_primaries", "bt709", "-color_trc", "bt709",
                     "-colorspace", "bt709", "-g", "60", "-keyint_min", "12", "-force_key_frames", "0,4,8,11.4",
                     "-preset", "fast", "-crf", "15", "-movflags", "+faststart",
                     "-an", out, *extra], stdin=renderer.stdout)
    renderer.stdout.close()
    codes = renderer.wait(), baseline.wait()
    result.check_returncode()
    if any(codes):
        raise SystemExit(f"Check scene bounds and input alignment (new, old) = {codes}")
print(out, out.stat().st_size, "bytes")
if gif:
    print(gif, gif.stat().st_size, "bytes")
