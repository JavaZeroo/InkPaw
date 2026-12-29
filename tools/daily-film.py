"""Render the silent 1.11 versus 1.12 replay with local sources only.

Run from the root using a MinGW-w64 C++17 compiler and FFmpeg with libx264.
Pass the old src directory as argument 1, optionally an .mp4 output path.
The default template is a local checkout at build/v111/src.
"""
import os
import subprocess as sp
import sys
from pathlib import Path

src = Path(sys.argv[1] if len(sys.argv) >= 2 else "build/v111/src").resolve()
out = Path(sys.argv[2] if len(sys.argv) >= 3 else "build/InkPaw-1.12-compare.mp4")
if not (src / "application.hpp").is_file() or src == Path("src").resolve():
    raise SystemExit("Please pass the 1.11.0 source directory containing application.hpp")
ffmpeg = os.getenv("FFMPEG") or next(Path("build/video-runtime/imageio_ffmpeg/binaries").glob("ffmpeg-*.exe"), "ffmpeg")
work = Path("build/film-112")
work.mkdir(exist_ok=True, parents=True)
before = work / "film111.exe"
after = work / "film112.exe"
data = work / "baseline.bin"
flags = ("-std=c++17 -O3 -ffast-math -static -s -Wall -Wextra -Wno-missing-field-initializers "
         "-DNOMINMAX -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -finput-charset=UTF-8").split()
libs = "-lgdiplus -lgdi32 -luser32 -lshell32 -lshcore -lole32 -luuid -lwinmm -ldwmapi -ladvapi32".split()
for program, includes in [(before, ["-DINKPAW_111", "-I" + str(src)]), (after, ["-Isrc"])]:
    sp.run(["g++", *flags, *includes, "tools/daily-film.cpp", "-o", program, *libs], check=True)
sp.run([before, data], check=True)
with sp.Popen([after, data], stdout=sp.PIPE) as renderer:
    result = sp.run([ffmpeg, "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "bgra", "-s", "1600x900",
                     "-framerate", "60", "-i", "pipe:0", "-vf", "scale=out_color_matrix=bt709,format=yuv420p",
                     "-c:v", "libx264", "-threads", "4", "-color_primaries", "bt709", "-color_trc", "bt709",
                     "-colorspace", "bt709", "-preset", "fast", "-crf", "15", "-movflags", "+faststart",
                     "-an", out], stdin=renderer.stdout)
    renderer.stdout.close()
    code = renderer.wait()
    result.check_returncode()
    if code:
        raise SystemExit("Render or input alignment check failed, code " + str(code))
data.unlink()
print(out, out.stat().st_size, "bytes")

