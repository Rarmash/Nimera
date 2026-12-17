"""Stage an external C SDK sample for a new disposable workspace image."""

import os
from pathlib import Path
import sys


def main():
    source = Path(os.environ["SDK_EXAMPLE_ELF"])
    with source.open("rb") as file:
        data = file.read(30 * 1024 + 1)
    if not 64 <= len(data) <= 30 * 1024:
        raise ValueError("the SDK example must fit in the 30 KiB NimFS file limit")
    if (data[:7] != b"\x7fELF\x02\x01\x01" or
            data[16:20] != b"\x02\x00\xb7\x00"):
        raise ValueError("the SDK example must be a little-endian AArch64 ELF64 executable")
    Path(sys.argv[1]).write_bytes(data)


if __name__ == "__main__":
    try:
        main()
    except (OSError, ValueError) as error:
        sys.exit(f"SDK example: {error}")
