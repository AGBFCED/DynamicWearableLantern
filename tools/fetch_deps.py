"""Populate missing DWL build dependencies from pinned upstream revisions."""
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

ROOT = Path(__file__).resolve().parents[1] / "deps"
REVISIONS = {
    "CommonLibSSE-NG-3.5.3": ("CharmedBaryon/CommonLibSSE-NG", "d5ac01b5935f7b057f337cfd316d886dce3266a4"),
    "fmt-9.1.0": ("fmtlib/fmt", "a33701196adfad74917046096bf5a2aa0ab0bb50"),
    "spdlog-1.11.0": ("gabime/spdlog", "ad0e89cbfb4d0c1ce4d097e134eb7be67baebb36"),
    "rapidcsv-8.80": ("d99kris/rapidcsv", "f032c527caa2533a3b5b17d11d9c29feaa1cca06"),
    "SKSE-Menu-Framework-3-API-HEAD": ("QTR-Modding/SKSE-Menu-Framework-3-API", "1dcb70179076aae4ab626f43c5baab2735ca5877"),
}


def main():
    ROOT.mkdir(exist_ok=True)
    for folder, (repo, sha) in REVISIONS.items():
        target = ROOT / folder
        if target.exists():
            print(f"Keeping existing {target}")
            continue
        with TemporaryDirectory(dir=ROOT) as tmp:
            def git(*args):
                subprocess.run(["git", "-c", "core.autocrlf=false", *args], cwd=tmp, check=True)

            git("init", "-q")
            git("fetch", "--depth=1", f"https://github.com/{repo}.git", sha)
            git("checkout", "--detach", sha)
            Path(tmp).rename(target)


if __name__ == "__main__":
    main()
