"""Run host-side Cppcheck and show its results above live ESP32 serial logs."""

import argparse
import concurrent.futures
from datetime import datetime, timedelta, timezone
import json
from pathlib import Path
import subprocess
import sys
import threading
import time

ROOT = Path(__file__).resolve().parents[1]
PROJECTS = ("smart_plug", "multisensor")
FILTERS = "+<src> +<include> +<../../components/ch9_common/src>"
FLAGS = "cppcheck: --enable=warning,style,performance,portability --platform=unix32"


def analyze():
    results = {}
    for project in PROJECTS:
        print(f"[HOST ANALYSIS] Checking {project} and ch9_common...", flush=True)
        completed = subprocess.run(
            [sys.executable, "-m", "platformio", "check", "-d",
             str(ROOT / "firmware" / project), "-e", "esp32dev",
             "--skip-packages", "--src-filters", FILTERS, "--flags", FLAGS,
             "--json-output"],
            cwd=ROOT, capture_output=True, text=True,
        )
        if completed.returncode:
            raise RuntimeError(completed.stderr or completed.stdout)
        rows = json.loads(completed.stdout)
        if not rows or not all(row["succeeded"] for row in rows):
            raise RuntimeError(f"{project}: analyzer did not complete successfully")
        results[project] = rows
    return results


def summary(results):
    lines = [
        "STATIC CODE ANALYSIS - COMPUTER OUTPUT",
        "Tool: Cppcheck | Model: unix32 | Package headers excluded",
    ]
    for project, rows in results.items():
        defects = [defect for row in rows for defect in row["defects"]]
        counts = {level: sum(d["severity"] == level for d in defects)
                  for level in ("high", "medium", "low")}
        lines.append(
            f"{project}: analysis completed | high={counts['high']} "
            f"medium={counts['medium']} low={counts['low']}"
        )
        for defect in defects:
            location = Path(defect["file"]).resolve().relative_to(ROOT).as_posix()
            lines.append(
                f"  {defect['severity']} {defect['id']} "
                f"{location}:{defect['line']} - {defect['message']}"
            )
    lines.append("Shared-source findings appear in both scans.")
    return lines


def write_report(path, lines):
    stamp = datetime.now(timezone(timedelta(hours=8), "PHT")).strftime("%Y-%m-%d %H:%M %Z")
    report = (
        "# Static analysis results\n\n"
        f"Generated on {stamp}.\n\n"
        "Application scope includes each firmware src and include directory plus "
        "components/ch9_common/src. The checks enable warning, style, performance "
        "and portability diagnostics.\n\n"
        "```text\n" + "\n".join(lines) + "\n```\n\n"
        "Package include paths are excluded because Cppcheck cannot parse the "
        "installed Xtensa standard library headers. The generic 32-bit model "
        "approximates ESP32 data sizes. These checks do not validate physical "
        "hardware or establish that flashed firmware matches the checked source.\n\n"
        "Reproduce the checks and monitor both boards from the repository root. "
        "Use the PlatformIO Python environment with pyserial installed.\n\n"
        "```powershell\n"
        "python tools/analyze_and_monitor.py --ports COM4 COM23 --seconds 30\n"
        "```\n\n"
        "The initial PlatformIO scans completed. A later rerun was blocked by "
        "ESP-IDF dependency validation of a missing or broken cJSON license link. "
        "The serial demonstration therefore displayed the saved initial results. "
        "To display that snapshot again without rerunning analysis, use "
        "--results docs/static_analysis_latest.json.\n\n"
        "Use --seconds 0 for continuous monitoring and Ctrl+C to stop. "
        "Close other monitors holding the same ports first. "
        "The script displays the analysis on the computer alongside serial logs. "
        "It does not send the analysis to the boards, reset them or flash firmware.\n"
    )
    path.write_text(report, encoding="utf-8")


def monitor(port, seconds, stop):
    import serial

    stream = serial.Serial(port=None, baudrate=115200, timeout=0.25)
    # Set control lines before opening to avoid intentionally resetting the board.
    stream.dtr = False
    stream.rts = False
    stream.port = port
    with stream:
        print(f"[SERIAL {port}] Listening at 115200 baud", flush=True)
        deadline = time.monotonic() + seconds if seconds else None
        previous = None
        repeated = 0
        while not stop.is_set() and (deadline is None or time.monotonic() < deadline):
            data = stream.readline()
            if data:
                line = data.decode("utf-8", errors="replace").rstrip()
                if line == previous:
                    repeated += 1
                    continue
                if repeated:
                    print(f"[{port}] Suppressed {repeated} consecutive duplicate lines", flush=True)
                print(f"[{port}] {line}", flush=True)
                previous, repeated = line, 0
        if repeated:
            print(f"[{port}] Suppressed {repeated} consecutive duplicate lines", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--ports", nargs="*", default=[])
    parser.add_argument("--seconds", type=int, default=30)
    parser.add_argument("--report", type=Path)
    parser.add_argument("--results", type=Path,
                        help="Display a saved analysis snapshot instead of rerunning")
    args = parser.parse_args()
    if args.seconds < 0:
        parser.error("--seconds must be zero or greater")
    results = json.loads(args.results.read_text(encoding="utf-8")) if args.results else analyze()
    if args.results:
        print(f"[HOST ANALYSIS] Saved snapshot from {args.results}", flush=True)
    lines = summary(results)
    print("\n".join(lines), flush=True)
    if args.report:
        write_report(args.report, lines)
    if args.ports:
        stop = threading.Event()
        with concurrent.futures.ThreadPoolExecutor(len(args.ports)) as executor:
            futures = [executor.submit(monitor, p, args.seconds, stop) for p in args.ports]
            try:
                for future in concurrent.futures.as_completed(futures):
                    future.result()
            finally:
                stop.set()


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        print("Monitoring stopped.")
    except Exception as error:
        print(f"Analysis/monitor error: {error}", file=sys.stderr)
        sys.exit(1)
