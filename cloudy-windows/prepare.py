"""Stage a clean Cloudy tree for Windows. No changes to a local upstream checkout."""
import os
from pathlib import Path
import shutil
import subprocess
import sys

here = Path(__file__).resolve().parent
shared = here.parent / "cloudy-mac"
rev = "dbc108249d9fa4986c467bfce9d77cf30b5b0931"


def stage(upstream, dest):
    dest = dest.resolve()
    dest.mkdir(parents=True, exist_ok=False)
    paths = ["LICENSE", "NEXT_VERSION", "main.go", "mygo.json", "go.mod", "go.sum",
             "internal", "drive", "resources", "docs/ui.md", "scripts"]
    git = ["git", "-c", "core.autocrlf=false", "-C", str(upstream)]
    files = subprocess.check_output([*git, "ls-tree", "-rz", "--name-only", rev, "--", *paths])
    env = dict(os.environ, GIT_INDEX_FILE=str(dest / "upstream.index"))
    subprocess.run([*git, "read-tree", rev], env=env, check=True)
    subprocess.run([*git, "checkout-index", "--prefix=" + dest.as_posix() + "/", "--stdin", "-z"],
                   env=env, input=files, check=True)
    (dest / "upstream.index").unlink()
    subprocess.run(["git", "apply", "--no-index", str(shared / "cloudy.patch")], cwd=dest,
                   env=dict(os.environ, GIT_CEILING_DIRECTORIES=str(dest.parent)), check=True)
    for folder, package in [("overlay", "app"), ("beat", "beat"), ("player", "player")]:
        for file in (shared / folder).glob("*.go"):
            if file.name != "surface_darwin.go":
                shutil.copyfile(file, dest / "internal" / package / file.name.replace("_darwin", "_windows"))
    for file in here.glob("*.go"):
        shutil.copyfile(file, dest / "internal" / "app" / file.name)


if __name__ == "__main__":
    stage(Path(sys.argv[1]), Path(sys.argv[2]))
