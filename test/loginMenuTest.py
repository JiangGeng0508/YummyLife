"""Exercise account, settings, rebirth and update pages with the Unix Makefiles build.

    python3 test/loginMenuTest.py /path/to/OneLifeData7 [/path/to/2HOLdata] [/path/to/AnotherPlanetData]

Requires SDL 1.2, Mesa EGL and OpenGL development libraries. The client writes
settings and caches, so only run it in a temporary copy of the content.
"""

import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile

root = Path(__file__).resolve().parents[1]
build = root / "devbuild/linux"


def link_test(tmp):
    obj = tmp / "loginMenuTest.o"
    exe = tmp / "loginMenuTest"
    subprocess.run(["c++", "-std=c++14", "-I", root, "-I/usr/include/SDL",
                    "-c", root / "test/loginMenuTest.cpp", "-o", obj], check=True)
    command = shlex.split((build / "CMakeFiles/YummyLife_linux.dir/link.txt").read_text())
    command[command.index("-o") + 1] = exe
    command += [obj, "-lEGL", "-lGL"]
    # Keep the linker redirects in sync with the test's SDL and updater mocks.
    symbols = subprocess.check_output(["nm", "-g", "--defined-only", obj], text=True)
    for line in symbols.splitlines():
        name = line.split()[-1]
        if name.startswith("__wrap_"):
            command.append("-Wl,--wrap=" + name[len("__wrap_"):])
    subprocess.run(command, cwd=build, check=True)
    return exe


def run_test(exe, data, run):
    run.mkdir()
    for name in ("graphics", "otherSounds", "languages"):
        shutil.copytree(root / "gameSource" / name, run / name)
    for name in ("wordList.txt", "us_english_60.txt", "language.txt"):
        shutil.copyfile(root / "gameSource" / name, run / name)
    for name in ("animations", "categories", "faces", "ground", "objects",
                 "sounds", "sprites", "transitions", "contentSettings"):
        if (data / name).is_dir():
            shutil.copytree(data / name, run / name)
    shutil.copyfile(data / "dataVersionNumber.txt", run / "dataVersionNumber.txt")
    # Check the mode against the source, so a missing file in the test copy
    # can't quietly turn an AHAP or 2HOL run into another OHOL pass.
    mode = "OHOL"
    marker = data / "isAHAP.txt"
    if marker.is_file():
        shutil.copyfile(marker, run / marker.name)
        if marker.read_text().strip() == "1":
            mode = "AHAP"
    if int((data / "dataVersionNumber.txt").read_text()) >= 20000:
        mode = "2HOL"
        # 2HOL ships the same sound under a shorter name.
        sounds = run / "otherSounds"
        shutil.copyfile(sounds / "tutorialChime.aiff", sounds / "chime.aiff")
    settings = run / "settings"
    settings.mkdir()
    for key, value in dict(fullscreen=0, countingOnVsync=0, targetFrameRate=60,
                           skipFPSMeasure=1, musicOff=1, soundEffectsOff=1,
                           useLifeTokenServer=0, useFitnessServer=0, ahapSkipDataUpdate=1,
                           tutorialDone=2, guestMode=0, autoLogIn=0).items():
        (settings / (key + ".ini")).write_text(str(value))
    (run / "yummylife.cfg").write_text(
        "cfg_version = 10\ninit_check_github = yes\nenable_live_resources = no\n")
    env = dict(os.environ, EGL_PLATFORM="surfaceless", LIBGL_ALWAYS_SOFTWARE="1",
               SDL_VIDEODRIVER="dummy", SDL_AUDIODRIVER="dummy")
    try:
        result = subprocess.run([exe], cwd=run, env=env, timeout=240)
    finally:
        log = run / "stderr.txt"
        output = log.read_text(errors="replace") if log.exists() else ""
        print(data, output[-1200:])
    result.check_returncode()
    if f"menu mode: {mode}" not in output.splitlines():
        raise RuntimeError(f"expected the {mode} menu for {data}")
    if not all(msg in output for msg in ("login menu passed", "settings menu passed",
                                         "death and rebirth passed", "mod update passed",
                                         "updates and final messages passed")):
        raise RuntimeError("client exited before completing the menu tests")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    with tempfile.TemporaryDirectory(prefix="yl-login-test-") as directory:
        tmp = Path(directory)
        binary = link_test(tmp)
        for index, source in enumerate(sys.argv[1:]):
            run_test(binary, Path(source), tmp / str(index))
