#!/usr/bin/env python3
"""Copy the supported Nimera C application SDK to a new directory."""

import argparse
from pathlib import Path
import shutil


FILES = {
    "LICENSE": "LICENSE",
    "sdk/README.md": "README.md",
    "sdk/example/Makefile": "example/Makefile",
    "sdk/example/main.c": "example/main.c",
    "include/nimera/types.h": "include/nimera/types.h",
    "include/nimera/abi/syscall.h": "include/nimera/abi/syscall.h",
    "include/nimera/abi/terminal.h": "include/nimera/abi/terminal.h",
    "include/nimera/abi/window.h": "include/nimera/abi/window.h",
    "user/include/nimera/user.h": "include/nimera/user.h",
    "user/include/nimera/gui.h": "include/nimera/gui.h",
    "user/runtime/start.S": "runtime/start.S",
    "user/runtime/syscall.S": "runtime/syscall.S",
    "user/runtime/gui/gui.c": "runtime/gui.c",
    "user/runtime/gui/font.c": "runtime/font.c",
    "user/apps/guidemo/linker.ld": "runtime/linker.ld",
}


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output", required=True, type=Path,
                        help="new directory in which to write the SDK")
    output = parser.parse_args().output
    source = Path(__file__).resolve().parents[1]
    try:
        # Validate all inputs before creating a destination.
        for filename in FILES:
            if not (source / filename).is_file():
                raise FileNotFoundError(f"SDK source is missing: {filename}")
        output.mkdir(parents=True, exist_ok=False)
        for filename, relative in FILES.items():
            dest = output / relative
            dest.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source / filename, dest)
    except OSError as error:
        parser.exit(1, f"SDK export failed: {error}\n")


if __name__ == "__main__":
    main()
