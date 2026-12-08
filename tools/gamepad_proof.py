"""Drive Prism's controller interface with a virtual pad and keep the frames it draws.

Run with: uv run --frozen --group proof python tools/gamepad_proof.py ...

Creates a kernel (uinput) Xbox Series style controller, starts Prism with --gamepad-frames so its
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
    "ls": "BTN_THUMBL",
    "rs": "BTN_THUMBR",
    "guide": "BTN_MODE",
}
HAT = {"up": ("ABS_HAT0Y", -1), "down": ("ABS_HAT0Y", 1), "left": ("ABS_HAT0X", -1), "right": ("ABS_HAT0X", 1)}
STICKS = {"left": ("ABS_X", "ABS_Y"), "right": ("ABS_RX", "ABS_RY")}
TRIGGERS = {"lt": "ABS_Z", "rt": "ABS_RZ"}
SCRIPT_HELP = """Script commands, one per line (blank lines and # comments are skipped):
  press <button>                 tap a button or D-pad direction
  hold <button> <seconds>        hold a button or D-pad direction
  stick <left|right> <x> <y> <seconds>   hold a stick at x, y in -1..1 (y up is -1), then centre it
  trigger <lt|rt> <seconds>      pull a trigger fully, then release it
  wait <seconds>                 pause"""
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
    parser.add_argument("--frames", type=Path, help="Folder Prism writes its frames to; must not exist yet (not with --attach)")
    parser.add_argument(
        "--press",
        default="",
        help="Comma-separated buttons, in order: " + ", ".join([*BUTTONS, *HAT]) + "; 'wait' pauses one second",
    )
    parser.add_argument(
        "--script",
        action="store_true",
        help="With --attach: hold one pad and run commands from stdin until it closes, like a controller that stays "
        "plugged in. " + SCRIPT_HELP.replace("\n", " "),
    )
    parser.add_argument("--gap", type=float, default=0.6, help="Seconds between presses (default 0.6)")
    parser.add_argument("--keep-running", type=float, default=2.0, help="Seconds to let Prism run after the last press")
    parser.add_argument("--log", type=Path, help="Write Prism's output here (default: <frames>/prism.log)")
    return parser.parse_args()


# Painted Wall never grabs a device whose phys starts with this (Painted Wall 5432cda5).
LEFT_ALONE_PHYS = "paintedwall/left-alone/prism-proof"


def make_pad(left_alone: bool):
    from evdev import AbsInfo, UInput, ecodes

    stick = AbsInfo(value=0, min=-32768, max=32767, fuzz=16, flat=128, resolution=0)
    trigger = AbsInfo(value=0, min=0, max=255, fuzz=0, flat=0, resolution=0)
    hat = AbsInfo(value=0, min=-1, max=1, fuzz=0, flat=0, resolution=0)
    keys = [getattr(ecodes, name) for name in BUTTONS.values()]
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
    # An Xbox Series pad: Painted Wall's virtual pad is an Xbox 360 one, which games are told to read, and must stay unique.
    # A tool run reads the pad itself; attach and script runs reach Prism through Painted Wall, which must grab it.
    phys = LEFT_ALONE_PHYS if left_alone else "py-evdev-uinput"
    pad = UInput(
        capabilities, name="Prism proof pad", vendor=0x045E, product=0x0B12, version=0x0110, bustype=ecodes.BUS_USB, phys=phys
    )
    return pad, ecodes


def press(pad, ecodes, name: str, seconds: float = 0.08) -> None:
    if name in BUTTONS:
        code = getattr(ecodes, BUTTONS[name])
        pad.write(ecodes.EV_KEY, code, 1)
        pad.syn()
        time.sleep(seconds)
        pad.write(ecodes.EV_KEY, code, 0)
        pad.syn()
        return
    axis, value = HAT[name]
    code = getattr(ecodes, axis)
    pad.write(ecodes.EV_ABS, code, value)
    pad.syn()
    time.sleep(seconds)
    pad.write(ecodes.EV_ABS, code, 0)
    pad.syn()


def hold_axes(pad, ecodes, values: dict[str, int], seconds: float) -> None:
    for axis, value in values.items():
        pad.write(ecodes.EV_ABS, getattr(ecodes, axis), value)
    pad.syn()
    time.sleep(seconds)
    for axis in values:
        pad.write(ecodes.EV_ABS, getattr(ecodes, axis), 0)
    pad.syn()


def run_command(pad, ecodes, words: list[str]) -> None:
    command, arguments = words[0], words[1:]
    if command == "press" and len(arguments) == 1 and (arguments[0] in BUTTONS or arguments[0] in HAT):
        press(pad, ecodes, arguments[0])
    elif command == "hold" and len(arguments) == 2 and (arguments[0] in BUTTONS or arguments[0] in HAT):
        press(pad, ecodes, arguments[0], float(arguments[1]))
    elif command == "stick" and len(arguments) == 4 and arguments[0] in STICKS:
        x_axis, y_axis = STICKS[arguments[0]]
        x, y = (max(-1.0, min(1.0, float(value))) for value in arguments[1:3])
        hold_axes(pad, ecodes, {x_axis: round(x * 32767), y_axis: round(y * 32767)}, float(arguments[3]))
    elif command == "trigger" and len(arguments) == 2 and arguments[0] in TRIGGERS:
        hold_axes(pad, ecodes, {TRIGGERS[arguments[0]]: 255}, float(arguments[1]))
    elif command == "wait" and len(arguments) == 1:
        time.sleep(float(arguments[0]))
    else:
        raise ValueError(f"unknown command: {' '.join(words)}")


def run_script(lines) -> int:
    pad, ecodes = make_pad(left_alone=False)
    try:
        print("pad ready", flush=True)
        for line in lines:
            words = line.split("#", 1)[0].split()
            if not words:
                continue
            try:
                run_command(pad, ecodes, words)
            except ValueError as error:
                print(error, file=sys.stderr, flush=True)
                continue
            print("done " + " ".join(words), flush=True)
    finally:
        pad.close()
    return 0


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
    pad, ecodes = make_pad(left_alone=False)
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
    if args.script and not args.attach:
        print("--script needs --attach", file=sys.stderr)
        return 2
    if args.attach and args.script:
        # readline, not iteration: iteration reads ahead in blocks and would hold commands back.
        return run_script(iter(sys.stdin.readline, ""))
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

    pad, ecodes = make_pad(left_alone=True)
    ready = threading.Event()
    with log_path.open("w", encoding="utf-8") as log:
        prism_arguments = [*data_arguments, "--gamepad-frames", str(args.frames)]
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
