"""Prepare or boot the local Nimera QEMU workspace."""

import json
import os
from pathlib import Path
import selectors
import subprocess
import sys
import tempfile
import time

DONE = b"NimFS format complete."
FAILED = b"Nimera kernel panic"


def qemu_args(image, qemu, machine, memory, elf, display=None):
    block = {"driver": "raw", "node-name": "workspace",
             "file": {"driver": "file", "filename": str(image)}}
    args = [qemu, "-machine", machine, "-m", memory, "-cpu", "cortex-a72",
            "-display", display or "none", "-monitor", "none", "-serial", "stdio",
            "-nic", "none", "-global", "virtio-mmio.force-legacy=false",
            "-blockdev", json.dumps(block), "-device",
            "virtio-blk-device,drive=workspace", "-device",
            f"loader,file={elf},cpu-num=0"]
    if display is not None:
        for device in ("virtio-gpu-device", "virtio-keyboard-device",
                       "virtio-tablet-device"):
            args += ["-device", device]
    return args


def format_image(image, *args):
    args = qemu_args(image, *args)
    with subprocess.Popen(args, stdin=subprocess.DEVNULL,
                          stdout=subprocess.PIPE,
                          stderr=subprocess.STDOUT) as guest:
        try:
            with selectors.DefaultSelector() as selector:
                selector.register(guest.stdout, selectors.EVENT_READ)
                deadline = time.monotonic() + 60
                seen = b""
                while time.monotonic() < deadline:
                    if not selector.select(max(0, deadline - time.monotonic())):
                        break
                    chunk = os.read(guest.stdout.fileno(), 4096)
                    if not chunk:
                        break
                    sys.stdout.buffer.write(chunk)
                    sys.stdout.buffer.flush()
                    seen += chunk
                    if FAILED in seen:
                        raise RuntimeError("Nimera could not format the image")
                    if DONE in seen:
                        break
                    seen = seen[-128:]
                if DONE not in seen:
                    raise RuntimeError("QEMU did not confirm formatting")
        finally:
            if guest.poll() is None:
                guest.terminate()
            try:
                status = guest.wait(timeout=10)
            except subprocess.TimeoutExpired:
                guest.kill()
                guest.wait()
                raise RuntimeError("QEMU did not exit after format")
        if status != 0:
            raise RuntimeError(f"QEMU exited with status {status}")


def main():
    mode, *args = sys.argv[1:]
    image = Path(os.environ["WORKSPACE_IMAGE"])
    if mode == "run":
        command = qemu_args(image, *args)
        os.execvp(command[0], command)
    if mode != "init":
        raise ValueError(f"Unknown workspace mode: {mode}")
    if os.path.lexists(image):
        raise FileExistsError(f"Refusing to overwrite {image}")
    image.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix=".nimera-init-", dir=image.parent) as tmp:
        staged = Path(tmp) / "workspace.img"
        with staged.open("xb") as file:
            file.truncate(64 * 1024 * 1024)
        format_image(staged, *args)
        # An intervening creator wins; never replace the destination.
        os.link(staged, image)
    print(f"Workspace ready: {image}")


if __name__ == "__main__":
    try:
        main()
    except (OSError, RuntimeError) as error:
        sys.exit(f"workspace: {error}")
