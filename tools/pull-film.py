"""Reproduce the 1.14.0 / 1.15.0 replay or extract its README GIF.

Run from the repository root. Native rendering uses MinGW-w64 and FFmpeg
with libx264. Extracting the GIF from a local video only requires FFmpeg.

python tools/pull-film.py build/v114/src build/InkPaw-1.15.0-compare.mp4
python tools/pull-film.py --from-video release/InkPaw-1.15.0-compare.mp4 --gif docs/media/pull-compare.gif
"""
import argparse
import os
from pathlib import Path
import subprocess as sp
import tempfile


FFMPEG = os.getenv("FFMPEG") or next(
    Path("build/video-runtime/imageio_ffmpeg/binaries").glob("ffmpeg-*.exe"), "ffmpeg"
)


def extract(video, gif):
    # Both cuts include all three repeated landings. Preserve the version,
    # speed and counter labels. Each GIF frame lasts exactly four centiseconds.
    graph = (
        "[0:v]trim=end_frame=540,select='lt(n,156)+gte(n,300)',setpts=N/(60*TB),"
        "fps=25,crop=1224:544:28:132,scale=864:384:flags=lanczos,split[frames][colors];"
        "[colors]palettegen=max_colors=100[pal];"
        "[frames][pal]paletteuse=dither=none:diff_mode=rectangle"
    )
    gif.parent.mkdir(exist_ok=True, parents=True)
    sp.run([FFMPEG, "-v", "error", "-y", "-i", video, "-filter_complex", graph,
            "-loop", "0", "-an", gif], check=True)
    print(gif, gif.stat().st_size, "bytes")


def render(previous, video, work):
    before, after = work / "film114.exe", work / "film115.exe"
    flags = ("-std=c++17 -O3 -ffast-math -static -s -Wall -Wextra -Wno-missing-field-initializers "
             "-DNOMINMAX -DUNICODE -D_UNICODE -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -finput-charset=UTF-8").split()
    libs = ("-lgdiplus -lgdi32 -luser32 -lshell32 -lshcore -lole32 -luuid "
            "-lwinmm -ldwmapi -ladvapi32 -lcomdlg32 -lversion").split()
    for program, includes in [(before, ["-I" + str(previous)]), (after, ["-DSECOND", "-Isrc"])]:
        sp.run(["g++", *flags, *includes, "tools/pull-film.cpp", "-o", program, *libs], check=True)
    # Keep partial encodes out of the destination if the native replay
    # rejects mismatched inputs, invalid contacts or the wrong baseline.
    movie = work / "comparison.mp4"
    with sp.Popen([before], stdout=sp.PIPE, cwd=work) as baseline, \
            sp.Popen([after], stdin=baseline.stdout, stdout=sp.PIPE, cwd=work) as renderer:
        baseline.stdout.close()
        result = sp.run([
            FFMPEG, "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "bgra", "-s", "1280x720",
            "-framerate", "60", "-i", "pipe:0", "-vf", "scale=out_color_matrix=bt709,format=yuv420p",
            "-c:v", "libx264", "-threads", "4", "-color_primaries", "bt709", "-color_trc", "bt709",
            "-colorspace", "bt709", "-g", "60", "-keyint_min", "12", "-force_key_frames", "0,5,9,12.6",
            "-preset", "fast", "-crf", "15", "-movflags", "+faststart", "-an", movie
        ], stdin=renderer.stdout)
        renderer.stdout.close()
        codes = renderer.wait(), baseline.wait()
        result.check_returncode()
        if any(codes):
            raise SystemExit(f"Check 1.14.0/1.15.0 source versions and replay inputs (new, old) = {codes}")
    movie.replace(video)
    (work / "movie.csv").replace(video.with_suffix(".csv"))
    print(video, video.stat().st_size, "bytes")


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("previous", type=Path, nargs="?", help="1.14.0 src directory")
    parser.add_argument("output", type=Path, nargs="?", help="output MP4 and matching CSV")
    parser.add_argument("--from-video", type=Path, help="extract the GIF from an existing MP4")
    parser.add_argument("--gif", type=Path, help="write the README animation")
    args = parser.parse_args()
    if args.gif and args.gif.suffix.lower() != ".gif":
        parser.error("--gif needs a .gif destination")
    if args.from_video:
        if args.previous or args.output or not args.gif:
            parser.error("--from-video takes a local MP4 and requires --gif")
        if not args.from_video.is_file() or args.from_video.suffix.lower() != ".mp4":
            parser.error("provide the local 1.15.0 comparison MP4")
        video = args.from_video
    else:
        previous = (args.previous or Path("build/v114/src")).resolve()
        if not (previous / "application.hpp").is_file() or previous == Path("src").resolve():
            parser.error("provide the 1.14.0 source directory containing application.hpp")
        video = args.output or Path("build/InkPaw-1.15.0-compare.mp4")
        if video.suffix.lower() != ".mp4":
            parser.error("expected an .mp4 destination")
        video.parent.mkdir(exist_ok=True, parents=True)
        with tempfile.TemporaryDirectory(dir=video.parent.resolve()) as work:
            render(previous, video, Path(work))
    if args.gif:
        extract(video, args.gif)


if __name__ == "__main__":
    main()
