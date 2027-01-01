"""Run from an x64 Visual Studio developer prompt with MSVC and Go."""
import ctypes
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import tempfile

from prepare import here, shared, rev, stage

build = here.parent / "build"
cache = build / "windows-tools"
sdk_hash = "acf6c7fe79226235b82bdfdcd507bffb3c0ef1ee807426085b1e646c03f8a8b3"
sdk_url = "https://github.com/google/filament/releases/download/v1.82.0/filament-v1.82.0-windows.tgz"


def run(*args, cwd=None, env=None):
    print("+", *args, flush=True)
    subprocess.run(args, cwd=cwd, check=True, env=env)


def filament(tmp):
    if "FILAMENT_SDK" in os.environ:
        return Path(os.environ["FILAMENT_SDK"]).resolve()
    archive = cache / "filament-1.82.0.tgz"
    if not archive.exists():
        pending = tmp / "download.tgz"
        run("curl.exe", "-fLSs", "--retry", "3", sdk_url, "-o", pending)
        pending.replace(archive)
    with archive.open("rb") as stream:
        if hashlib.file_digest(stream, "sha256").hexdigest() != sdk_hash:
            raise RuntimeError(f"Filament SHA-256 mismatch: {archive}")
    sdk = tmp / "sdk"
    sdk.mkdir()
    run("tar.exe", "-xzf", archive, "-C", sdk, "bin/matc.exe", "include", "lib/x86_64/md")
    return sdk


def renderer(tmp, sdk, out):
    native = shared / "native"
    for name in ["stage", "air"]:
        run(sdk / "bin/matc.exe", "-p", "desktop", "-a", "vulkan", "-o",
            out / "resources" / (name + ".filamat"), native / (name + ".mat"))
    cc = ["cl", "/nologo", "/Zc:__cplusplus", "/std:c++20", "/EHsc", "/MD", "/utf-8", "/O2",
          "/I" + str(sdk / "include")]
    for test in [native / "ShowTest.cpp", here / "TextTest.cpp"]:
        run(*cc, test, "gdi32.lib", "user32.lib", cwd=tmp)
        run(tmp / (test.stem + ".exe"), cwd=tmp)
    libs = ("filament backend filabridge filaflat utils ibl geometry abseil smol-v bluevk "
            "bluegl zstd gdi32 user32 opengl32 shlwapi shell32 ole32 advapi32 ws2_32").split()
    run(*cc, "/DNDEBUG", "/LD", here / "Stage.cpp", "/Fe:" + str(out / "LiveStage.dll"),
        "/link", "/LIBPATH:" + str(sdk / "lib/x86_64/md"), "/IMPLIB:" + str(tmp / "LiveStage.lib"),
        *(lib + ".lib" for lib in libs), cwd=tmp)
    library = ctypes.WinDLL(str(out / "LiveStage.dll"))
    for name in ["CLCreate", "CLCover", "CLText", "CLDraw", "CLDestroy"]:
        getattr(library, name)
    # Release the image before moving the staging directory on Windows.
    ctypes.windll.kernel32.FreeLibrary(ctypes.c_void_p(library._handle))


def source(tmp):
    if "CLOUDY_SOURCE" in os.environ:
        upstream = Path(os.environ["CLOUDY_SOURCE"])
    else:
        upstream = tmp / "upstream"
        run("git", "init", "-q", upstream)
        run("git", "-C", upstream, "remote", "add", "origin", "https://github.com/nya-owo/cloudy.git")
        run("git", "-C", upstream, "fetch", "--depth=1", "--filter=blob:none", "origin", rev)
        run("git", "-C", upstream, "sparse-checkout", "set", "--no-cone",
            "/go.*", "/main.go", "/mygo.json", "/drive/", "/internal/", "/resources/",
            "/docs/ui.md", "/LICENSE", "/NEXT_VERSION", "/scripts/")
        run("git", "-C", upstream, "checkout", "--detach", rev)
    src = tmp / "source"
    stage(upstream, src)
    return src


def render_check(test, tmp):
    # Only use an installed software Vulkan device in CI. Neither the
    # driver nor any browser files are included in the player.
    env = os.environ.copy()
    if env.get("GITHUB_ACTIONS") == "true":
        chrome = Path(os.environ["ProgramFiles"]) / "Google/Chrome/Application"
        driver = next(chrome.glob("*/vk_swiftshader.dll"), None)
        if driver is None:
            print("No SwiftShader device on this host, skipping GPU capture.")
            return
        # Use SwiftShader's documented direct Vulkan entry point. Only the
        # disposable test copy sees this runtime, never the shipping folder.
        # https://github.com/google/swiftshader#usage
        sandbox = tmp / "vk-test"
        sandbox.mkdir()
        shutil.copyfile(driver, sandbox / "vulkan-1.dll")
        shutil.copyfile(test.parent / "LiveStage.dll", sandbox / "LiveStage.dll")
        shutil.copytree(test.parent / "resources", sandbox / "resources")
        test = Path(shutil.copyfile(test, sandbox / test.name))
        print("Testing Vulkan with", driver, flush=True)
    elif env.get("CLOUDY_RENDER_TEST") != "1":
        return
    captures = build / "windows-captures"
    captures.mkdir(exist_ok=True)
    env["CLOUDY_STAGE_CAPTURE"] = str(captures)
    run(test, "-test.run=^TestConcertWindowsRender$", "-test.v", cwd=tmp, env=env)


def main(tmp):
    src = source(tmp)
    sdk = filament(tmp)
    out = tmp / "Cloudy-Windows-x64"
    shutil.copytree(src / "resources", out / "resources")
    renderer(tmp, sdk, out)
    os.environ.update(GOWORK="off", CGO_ENABLED="0", GOOS="windows", GOARCH="amd64")
    run("go", "vet", "-trimpath", "-buildvcs=false", "./internal/...", cwd=src)
    run("go", "test", "-buildvcs=false", "-trimpath", "-count=2", "./internal/app", "./internal/beat",
        "-run", "Test(CmdNumberChoosesTab|NowPlayingTabsStayPut|Concert|AnalysisFitsSmallestWindow)", cwd=src)
    test = out / "package.test.exe"
    run("go", "test", "-buildvcs=false", "-trimpath", "-c", "-o", test, "./internal/app", cwd=src)
    run(test, "-test.run=^TestConcertWindowsPackage$", "-test.v", cwd=src,
        env=dict(os.environ, CLOUDY_CHECK_PACKAGE="1"))
    render_check(test, tmp)
    test.unlink()
    run("go", "build", "-buildvcs=false", "-trimpath", "-ldflags=-s -w -H=windowsgui",
        "-o", out / "Cloudy.exe", ".", cwd=src)
    shutil.copyfile(src / "LICENSE", out / "Cloudy-LICENSE")
    for name in ["NOTICE", "Filament-LICENSE"]:
        shutil.copyfile(here / name, out / name)
    dest = build / out.name
    # Only replace packaged files in this build directory.
    shutil.copytree(out, dest, dirs_exist_ok=True)
    print(dest / "Cloudy.exe")


if __name__ == "__main__":
    cache.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=build) as temp:
        main(Path(temp))
