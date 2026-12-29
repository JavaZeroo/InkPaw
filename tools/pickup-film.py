"""Replay a 60 Hz drag with the native 1.15.0 and 1.16.0 Windows renderers.

Run from the project root with MinGW-w64 and FFmpeg on PATH.
    python tools/pickup-film.py build/v115/src
"""
import argparse
import os
import struct
import subprocess as sp
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor


def compile_film(src, output, baseline):
    flags = ("-std=c++17 -O3 -ffast-math -static -s -DNOMINMAX -DUNICODE -D_UNICODE "
             "-D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00").split()
    if baseline:
        flags.append("-DBASELINE")
    libs = ("-lgdiplus -lgdi32 -luser32 -lshell32 -lshcore -lole32 -luuid "
            "-lwinmm -ldwmapi -ladvapi32 -lcomdlg32 -lversion").split()
    sp.run(["g++", *flags, "-I", src, "tools/pickup-film.cpp", "-o", output, *libs], check=True)


def render(before, after, gif):
    ffmpeg = os.getenv("FFMPEG", "ffmpeg")
    # Send the two panels stacked vertically. Downsample each at 2x, then place
    # them side by side. 20 fps preserves every input frame at one third speed.
    graph = (
        "scale=448:852:flags=lanczos,split[a][b];"
        "[a]crop=448:426:0:0[left];[b]crop=448:426:0:426[right];"
        "[left][right]hstack,split[frames][colors];"
        "[colors]palettegen=max_colors=160[pal];"
        "[frames][pal]paletteuse=dither=none:diff_mode=rectangle"
    )
    command = [ffmpeg, "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "bgr0",
               "-s", "896x1704", "-framerate", "20", "-i", "pipe:0", "-filter_complex",
               graph, "-an", "-loop", "0", "-final_delay", "80", gif]
    with sp.Popen([before], stdout=sp.PIPE) as old, sp.Popen([after], stdout=sp.PIPE) as new, \
            sp.Popen(command, stdin=sp.PIPE) as encoder:
        for j in range(85):
            header = old.stdout.read(12)
            if (len(header) != 12 or header != new.stdout.read(12)
                    or struct.unpack("<iii", header)[0] != j):
                raise RuntimeError(f"Unexpected frame or unequal pointer positions at frame {j}")
            for source in (old, new):
                pixels = source.stdout.read(896 * 852 * 4)
                if len(pixels) != 896 * 852 * 4:
                    raise RuntimeError(f"Incomplete frame {j}")
                encoder.stdin.write(pixels)
        encoder.stdin.close()
        for job in (old, new, encoder):
            if job.wait():
                raise sp.CalledProcessError(job.returncode, job.args)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("previous", type=Path, help="src directory from tag v1.15.0")
    parser.add_argument("--gif", type=Path, default=Path("docs/media/pickup-compare.gif"))
    args = parser.parse_args()
    if not (args.previous / "application.hpp").is_file() or args.previous.resolve() == Path("src").resolve():
        parser.error("Provide the src directory from tag v1.15.0")
    if args.gif.suffix.lower() != ".gif":
        parser.error("Expected a .gif destination")
    work = Path("build/pickup-film")
    work.mkdir(exist_ok=True, parents=True)
    before, after = work / "baseline.exe", work / "current.exe"
    with ThreadPoolExecutor(2) as pool:
        baseline = pool.submit(compile_film, args.previous, before, True)
        compile_film(Path("src"), after, False)
        baseline.result()
    # Only publish if both replays match the reference landings and pass
    # the anchor and flat-pad checks, and the encoder finishes successfully.
    result = work / "comparison.gif"
    render(before, after, result)
    args.gif.parent.mkdir(exist_ok=True, parents=True)
    result.replace(args.gif)
    print(args.gif, args.gif.stat().st_size, "bytes")


if __name__ == "__main__":
    main()
