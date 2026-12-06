#!/usr/bin/env python3
"""Build the Linux x86-64 MAX1000 package and its Boards Manager index."""

import argparse
import hashlib
import json
import platform
import re
import shutil
import subprocess
import tarfile
import tempfile
from pathlib import Path


def relocate_platform(source, destination, version):
    replacements = {
        "version": version,
        "max1000.firmware.path": "{build.board.platform.path}/firmware",
        "max1000.loader.path": "{build.board.platform.path}/tools/max1000_riscv_loader",
    }
    text = source.read_text(encoding="utf-8")
    for name, value in replacements.items():
        text, count = re.subn(rf"(?m)^{re.escape(name)}=.*$", f"{name}={value}", text)
        if count != 1:
            raise ValueError(f"Expected one {name} setting in {source}")
    destination.write_text(text, encoding="utf-8")


def stage_platform(repo, stage, version):
    source = repo / "arduino/hardware/max1000/riscv"
    stage.mkdir()
    for name in ("boards.txt", "COPYING.LESSER"):
        shutil.copy2(source / name, stage / name)
    for name in ("cores/arduino", "variants/max1000_riscv"):
        shutil.copytree(source / name, stage / name)
    relocate_platform(source / "platform.txt", stage / "platform.txt", version)

    firmware = stage / "firmware"
    firmware.mkdir()
    for name in ("init.S", "bram_sdram.lds"):
        shutil.copy2(repo / "firmware" / name, firmware / name)
    sketch = stage / "examples/Max1000Led"
    sketch.mkdir(parents=True)
    shutil.copy2(repo / "arduino/examples/Max1000Led/Max1000Led.ino", sketch)

    tools = stage / "tools"
    tools.mkdir()
    wrapper = tools / "upload_wrapper.sh"
    shutil.copy2(source / "tools/upload_wrapper.sh", wrapper)
    wrapper.chmod(0o755)
    subprocess.run(
        ["g++", "-std=c++20", "-O2", "-Wall", "-Wextra",
         "tools/uart/max1000_riscv_loader.cpp", "tools/uart/UART.cpp",
         "-o", str(tools / "max1000_riscv_loader")],
        cwd=repo, check=True,
    )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", default="0.2.0")
    parser.add_argument("--base-url", default="http://127.0.0.1:8765")
    args = parser.parse_args()
    if not re.fullmatch(r"[0-9]+\.[0-9]+\.[0-9]+", args.version):
        parser.error("--version must have the form MAJOR.MINOR.PATCH")
    if platform.system() != "Linux" or platform.machine() != "x86_64":
        parser.error("this release contains a native Linux x86-64 UART loader")

    repo = Path(__file__).resolve().parents[1]
    output = repo / "build/boards-manager"
    output.mkdir(parents=True, exist_ok=True)
    archive_root = f"max1000-riscv-{args.version}"
    with tempfile.TemporaryDirectory(dir=output) as temporary:
        temporary = Path(temporary)
        stage = temporary / archive_root
        stage_platform(repo, stage, args.version)
        archive = temporary / f"{archive_root}.tar.gz"
        with tarfile.open(archive, "w:gz") as package:
            package.add(stage, arcname=archive_root)
        with archive.open("rb") as contents:
            checksum = hashlib.file_digest(contents, "sha256").hexdigest()

        index = {"packages": [{
            "name": "max1000",
            "maintainer": "AnaZec",
            "websiteURL": "https://github.com/AnaZec/riscv-max1000-platform-tooling",
            "platforms": [{
                "name": "MAX1000 RISC-V Boards",
                "architecture": "riscv",
                "version": args.version,
                "category": "Contributed",
                "url": f"{args.base_url.rstrip('/')}/{archive.name}",
                "archiveFileName": archive.name,
                "checksum": f"SHA-256:{checksum}",
                "size": str(archive.stat().st_size),
                "boards": [{"name": "MAX1000"}],
                "toolsDependencies": [],
            }],
            "tools": [],
        }]}
        index_file = temporary / "package_max1000_index.json"
        index_file.write_text(json.dumps(index, indent=2) + "\n", encoding="utf-8")
        archive.replace(output / archive.name)
        index_file.replace(output / index_file.name)

    print(f"Archive: {output / archive.name}")
    print(f"Index:   {output / index_file.name}")
    print(f"Boards Manager URL: {args.base_url.rstrip('/')}/{index_file.name}")


if __name__ == "__main__":
    main()
