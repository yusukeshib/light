#!/usr/bin/env python3
"""Project-local Arduino workflow. Requires Python 3.9+ and make."""
import argparse
import hashlib
import io
import json
import os
from pathlib import Path
import platform
import shutil
import subprocess
import sys
import tarfile
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
LOCK = json.loads((ROOT / "toolchain.lock.json").read_text())
STATE = ROOT / ".arduino"
CLI = STATE / "bin" / "arduino-cli"
CONFIG = STATE / "arduino-cli.yaml"
BUILD = ROOT / "build"
SKETCH = ROOT / "firmware" / "light"


def fail(message):
    raise RuntimeError(message)


def run(*args, capture=False):
    # Prevent shell/user Arduino environment overrides from changing the build.
    env = {k: v for k, v in os.environ.items() if not k.startswith("ARDUINO_")}
    return subprocess.run(
        [str(CLI), "--config-file", str(CONFIG), *args], cwd=ROOT,
        env=env, check=True, text=True, stdout=subprocess.PIPE if capture else None,
    ).stdout


def configure():
    STATE.mkdir(exist_ok=True)
    # JSON is valid YAML; absolute paths also work when the checkout is moved.
    CONFIG.write_text(json.dumps({
        "board_manager": {"additional_urls": [LOCK["package_index"]]},
        "directories": {
            "data": str(STATE / "data"),
            "downloads": str(STATE / "downloads"),
            "user": str(STATE / "user"),
        },
    }, indent=2) + "\n")


def bootstrap():
    version = LOCK["arduino_cli"]["version"]
    if CLI.exists():
        check_cli()
        return
    host = f"{platform.system()}-{platform.machine()}"
    asset = LOCK["arduino_cli"]["archives"].get(host)
    if not asset:
        fail(f"Unsupported host: {host}. Supported: macOS ARM64/x86_64, Linux x86_64.")
    url = f"https://github.com/arduino/arduino-cli/releases/download/v{version}/{asset['file']}"
    print(f"Downloading Arduino CLI {version} for {host}", flush=True)
    with urllib.request.urlopen(url, timeout=120) as response:
        archive = response.read()
    if hashlib.sha256(archive).hexdigest() != asset["sha256"]:
        fail("Arduino CLI archive checksum mismatch; nothing extracted.")
    CLI.parent.mkdir(parents=True, exist_ok=True)
    with tarfile.open(fileobj=io.BytesIO(archive), mode="r:gz") as tar:
        # Extract only the binary, never arbitrary archive paths or symlinks.
        member = tar.getmember("arduino-cli")
        if not member.isfile():
            fail("CLI archive does not contain a regular executable file.")
        with tar.extractfile(member) as source, CLI.with_suffix(".tmp").open("wb") as dest:
            shutil.copyfileobj(source, dest)
    CLI.with_suffix(".tmp").chmod(0o755)
    CLI.with_suffix(".tmp").replace(CLI)
    check_cli()


def check_cli():
    if not CLI.exists():
        fail("Run make setup first.")
    version = json.loads(run("version", "--json", capture=True))["VersionString"]
    if version != LOCK["arduino_cli"]["version"]:
        fail(f"CLI version mismatch: {version}. Expected {LOCK['arduino_cli']['version']}.")


def check_dependencies():
    check_cli()
    core = STATE / "data/packages/esp32/hardware/esp32" / LOCK["esp32_core"]
    if not (core / "platform.txt").is_file():
        fail("Pinned ESP32 core missing; run make setup.")
    installed = [p.name for p in core.parent.iterdir() if (p / "platform.txt").is_file()]
    if installed != [LOCK["esp32_core"]]:
        fail("Unexpected ESP32 core version in .arduino; keep only the locked version.")
    for name, version in LOCK["libraries"].items():
        properties = STATE / "user/libraries" / name.replace(" ", "_") / "library.properties"
        if not properties.exists() or f"version={version}" not in properties.read_text().splitlines():
            fail(f"Missing or mismatched {name}@{version}; run make setup.")


def select_port(ports, explicit=""):
    serial = [p["port"] for p in ports if p["port"].get("protocol") == "serial"]
    if explicit:
        if explicit not in [p["address"] for p in serial]:
            fail(f"Port not found: {explicit}. Run make ports.")
        return explicit
    candidates = [p["address"] for p in serial
                  if p.get("properties", {}).get("vid", "").upper() == "0X303A"
                  and p.get("properties", {}).get("pid", "").upper() == "0X1001"]
    if len(candidates) != 1:
        fail(f"Found {len(candidates)} ESP USB serial ports. Connect your XIAO, or specify PORT=… (make ports).")
    return candidates[0]


def port():
    result = json.loads(run("board", "list", "--json", capture=True))
    return select_port(result.get("detected_ports", []), os.environ.get("PORT", ""))


def build():
    check_dependencies()
    # Clean build avoids reusing artifacts from an earlier dependency/configuration set.
    flags = []
    if os.environ.get("PREVIEW", "") not in ("", "0"):
        print("Building preview firmware (cycles through all weather animations)", flush=True)
        flags = ["--build-property", "compiler.cpp.extra_flags=-DLIGHT_PREVIEW=1"]
    run("compile", "--fqbn", LOCK["fqbn"], "--clean", "--jobs", "4",
        "--warnings", "default", *flags, "--build-path", str(BUILD), str(SKETCH))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("command", choices=["setup", "build", "upload", "monitor", "ports", "doctor", "clean"])
    command = parser.parse_args().command
    if command == "clean":
        shutil.rmtree(BUILD, ignore_errors=True)
        return
    configure()
    if command == "setup":
        bootstrap()
        run("core", "update-index")
        run("core", "install", f"esp32:esp32@{LOCK['esp32_core']}")
        run("lib", "update-index")
        for name, version in LOCK["libraries"].items():
            run("lib", "install", "--no-deps", f"{name}@{version}")
        check_dependencies()
        print("Setup complete.")
    elif command == "build":
        build()
    elif command == "upload":
        check_dependencies()
        address = port()
        build()
        print(f"Uploading to {address}", flush=True)
        run("upload", "--fqbn", LOCK["fqbn"], "--port", address,
            "--input-dir", str(BUILD), "--verify", str(SKETCH))
    elif command == "monitor":
        check_dependencies()
        run("monitor", "--port", port(), "--config", f"baudrate={LOCK['serial_baud']}")
    elif command == "ports":
        check_cli()
        run("board", "list")
    elif command == "doctor":
        check_dependencies()
        run("version")
        run("core", "list")
        run("lib", "list")
        print(f"Board: {LOCK['fqbn']}")


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        sys.exit(130)
    except (RuntimeError, OSError, subprocess.CalledProcessError) as error:
        print(f"Error: {error}", file=sys.stderr)
        sys.exit(1)
