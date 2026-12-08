"""Drive Prism's controller interface with a virtual pad and keep the frames it draws.

Run with: uv run --frozen --group proof python tools/gamepad_proof.py ...

Creates a kernel (uinput) Xbox 360 style controller, starts Prism with --gamepad-frames so its
window stays unmapped and writes a PNG per settled frame, presses the given buttons through the
kernel device, then stops Prism with SIGTERM. The presses take the player's path: kernel event,
SDL, Prism's key routing, the window.
"""

from __future__ import annotations

import argparse
import os
import signal
import subprocess
import sys
import threading
import time
from pathlib import Path

BUTTONS = {
    "a": "BTN_SOUTH",
    "b": "BTN_EAST",
    "x": "BTN_WEST",
    "y": "BTN_NORTH",
    "start": "BTN_START",
    "back": "BTN_SELECT",
    "lb": "BTN_TL",
    "rb": "BTN_TR",
}
HAT = {"up": ("ABS_HAT0Y", -1), "down": ("ABS_HAT0Y", 1), "left": ("ABS_HAT0X", -1), "right": ("ABS_HAT0X", 1)}
READY_LINE = "Gamepad: connected"


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    target = parser.add_mutually_exclusive_group(required=True)
    target.add_argument("--prism", type=Path, help="Prism Launcher executable to run")
    target.add_argument(
        "--flatpak",
        metavar="APP_ID",
        help="Installed Flatpak to run instead, e.g. org.prismlauncher.PrismLauncher; it is stopped through its own "
        "app-flatpak-<id>-<instance>.scope, since 'flatpak run' does not pass signals on",
    )
    target.add_argument(
        "--attach",
        action="store_true",
        help="Start no Prism: only create the pad and press, for a Prism someone else started (e.g. Painted Wall); "
        "its own log shows what arrived",
    )
    parser.add_argument("--data", type=Path, help="Prism data folder for the run (passed as --dir); default: Prism's own")
    parser.add_argument("--launch", metavar="INSTANCE_ID", help="Passed to Prism as --launch: open on this instance and play it")
    parser.add_argument("--frames", type=Path, help="Folder Prism writes its frames to; must not exist yet (not with --attach)")
    parser.add_argument(
        "--press",
        default="",
        help="Comma-separated buttons, in order: " + ", ".join([*BUTTONS, *HAT]) + "; 'wait' pauses one second",
    )
    parser.add_argument("--gap", type=float, default=0.6, help="Seconds between presses (default 0.6)")
    parser.add_argument("--keep-running", type=float, default=2.0, help="Seconds to let Prism run after the last press")
    parser.add_argument("--log", type=Path, help="Write Prism's output here (default: <frames>/prism.log)")
    return parser.parse_args()


def make_pad():
    from evdev import AbsInfo, UInput, ecodes

    stick = AbsInfo(value=0, min=-32768, max=32767, fuzz=16, flat=128, resolution=0)
    trigger = AbsInfo(value=0, min=0, max=255, fuzz=0, flat=0, resolution=0)
    hat = AbsInfo(value=0, min=-1, max=1, fuzz=0, flat=0, resolution=0)
    keys = [getattr(ecodes, name) for name in BUTTONS.values()] + [ecodes.BTN_MODE, ecodes.BTN_THUMBL, ecodes.BTN_THUMBR]
    capabilities = {
        ecodes.EV_KEY: keys,
        ecodes.EV_ABS: [
            (ecodes.ABS_X, stick),
            (ecodes.ABS_Y, stick),
            (ecodes.ABS_RX, stick),
            (ecodes.ABS_RY, stick),
            (ecodes.ABS_Z, trigger),
            (ecodes.ABS_RZ, trigger),
            (ecodes.ABS_HAT0X, hat),
            (ecodes.ABS_HAT0Y, hat),
        ],
    }
    pad = UInput(capabilities, name="Prism proof pad", vendor=0x045E, product=0x028E, version=0x0110, bustype=ecodes.BUS_USB)
    return pad, ecodes


def press(pad, ecodes, name: str) -> None:
    if name in BUTTONS:
        code = getattr(ecodes, BUTTONS[name])
        pad.write(ecodes.EV_KEY, code, 1)
        pad.syn()
        time.sleep(0.08)
        pad.write(ecodes.EV_KEY, code, 0)
        pad.syn()
        return
    axis, value = HAT[name]
    code = getattr(ecodes, axis)
    pad.write(ecodes.EV_ABS, code, value)
    pad.syn()
    time.sleep(0.08)
    pad.write(ecodes.EV_ABS, code, 0)
    pad.syn()


def scope_active(scope: str) -> bool:
    return subprocess.run(["systemctl", "--user", "is-active", "--quiet", scope], check=False).returncode == 0


def group_alive(group: int) -> bool:
    try:
        os.killpg(group, 0)
    except ProcessLookupError:
        return False
    return True


def stop(prism: subprocess.Popen, scope: str | None) -> None:
    """SIGTERM to Prism and everything it started, then SIGKILL after the 5 s Painted Wall's Close game allows."""
    started = time.monotonic()
    if scope:
        subprocess.run(["systemctl", "--user", "kill", "--signal=SIGTERM", scope], check=False)
        while scope_active(scope) and time.monotonic() - started < 5:
            time.sleep(0.05)
        stopped = not scope_active(scope)
    else:
        # Prism leads its own process group, so a game it started is stopped with it.
        os.killpg(prism.pid, signal.SIGTERM)
        try:
            prism.wait(timeout=5)
        except subprocess.TimeoutExpired:
            pass
        while group_alive(prism.pid) and time.monotonic() - started < 5:
            time.sleep(0.05)
        stopped = not group_alive(prism.pid)
    if stopped:
        print(f"Prism stopped on SIGTERM after {time.monotonic() - started:.2f} s")
    else:
        print("Prism did not stop within 5 s of SIGTERM; sending SIGKILL", file=sys.stderr)
        if scope:
            subprocess.run(["systemctl", "--user", "kill", "--signal=SIGKILL", scope], check=False)
        else:
            os.killpg(prism.pid, signal.SIGKILL)
    prism.wait()


def attach(steps: list[str], gap: float) -> int:
    pad, ecodes = make_pad()
    try:
        # Long enough for SDL, or a pad guard in between, to pick up the new device.
        time.sleep(3.0)
        for step in steps:
            if step == "wait":
                time.sleep(1.0)
                continue
            press(pad, ecodes, step)
            print(f"pressed {step}", flush=True)
            time.sleep(gap)
    finally:
        pad.close()
    return 0


def main() -> int:
    args = parse_args()
    # Prism changes into its data folder, so every path it is given must be absolute.
    data_arguments = ["--dir", str(args.data.resolve(strict=True))] if args.data else []
    steps = [step.strip().lower() for step in args.press.split(",") if step.strip()]
    unknown = [step for step in steps if step != "wait" and step not in BUTTONS and step not in HAT]
    if unknown:
        print(f"Unknown buttons: {', '.join(unknown)}", file=sys.stderr)
        return 2
    if args.attach:
        return attach(steps, args.gap)
    if not args.frames:
        print("--frames is required unless --attach", file=sys.stderr)
        return 2
    args.frames = args.frames.resolve()
    if args.frames.exists():
        print(f"{args.frames} already exists; give a new folder so frames from runs never mix", file=sys.stderr)
        return 2
    args.frames.mkdir(parents=True)
    log_path = args.log or args.frames / "prism.log"

    pad, ecodes = make_pad()
    ready = threading.Event()
    with log_path.open("w", encoding="utf-8") as log:
        prism_arguments = [*data_arguments, "--gamepad-frames", str(args.frames)]
        if args.launch:
            prism_arguments += ["--launch", args.launch]
        scope = None
        if args.flatpak:
            id_read, id_write = os.pipe()
            prism = subprocess.Popen(
                ["flatpak", "run", f"--instance-id-fd={id_write}", args.flatpak, *prism_arguments],
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                pass_fds=(id_write,),
            )
            os.close(id_write)
            with os.fdopen(id_read) as instance:
                scope = f"app-flatpak-{args.flatpak}-{instance.read().strip()}.scope"
        else:
            prism = subprocess.Popen(
                [str(args.prism.resolve(strict=True)), *prism_arguments],
                stdout=subprocess.PIPE,
                stderr=subprocess.STDOUT,
                text=True,
                start_new_session=True,
            )

        def pump() -> None:
            assert prism.stdout is not None
            for line in prism.stdout:
                log.write(line)
                log.flush()
                if READY_LINE in line:
                    ready.set()

        reader = threading.Thread(target=pump, daemon=True)
        reader.start()
        try:
            if not ready.wait(timeout=60):
                print(f"Prism never reported the pad ('{READY_LINE}'); see {log_path}", file=sys.stderr)
                return 1
            time.sleep(1.0)
            for step in steps:
                if step == "wait":
                    time.sleep(1.0)
                    continue
                press(pad, ecodes, step)
                print(f"pressed {step}", flush=True)
                time.sleep(args.gap)
            time.sleep(args.keep_running)
        finally:
            if prism.poll() is None or (scope is None and group_alive(prism.pid)):
                stop(prism, scope)
            reader.join(timeout=5)
            pad.close()
    frames = sorted(args.frames.glob("frame-*.png"))
    print(f"Prism exited {prism.returncode}; {len(frames)} frames in {args.frames}; log {log_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
