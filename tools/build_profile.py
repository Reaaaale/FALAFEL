#!/usr/bin/env python3
"""Configure/build an official profile, without flashing or provisioning."""
import argparse
from pathlib import Path
import shlex
import subprocess

REPO = Path(__file__).resolve().parents[1]
PROFILES = {
    "mac_simulator": ("simulator", None),
    "c6_lab": ("firmware", "esp32c6"),
    "c6_mtls_lab": ("firmware", "esp32c6"),
    "s3_graphics": ("experiments/esp32s3-graphics", "esp32s3"),
    "s3_device": (None, None),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("profile", choices=PROFILES)
    parser.add_argument("-B", "--build-dir", type=Path)
    parser.add_argument("-D", dest="definitions", action="append", default=[],
                        metavar="KEY=VALUE", help="additional CMake cache definition")
    parser.add_argument("--defaults", type=Path, action="append", default=[],
                        help="additional ESP-IDF local defaults, loaded last")
    parser.add_argument("--configure-only", action="store_true")
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()
    source, target = PROFILES[args.profile]
    if source is None:
        parser.error("s3_device is unavailable: integrated S3 firmware is not implemented")
    build = (args.build_dir or REPO / "build/profiles" / args.profile).resolve()
    if args.profile == "c6_mtls_lab" and build.is_relative_to(REPO):
        parser.error("c6_mtls_lab requires -B outside the repository (embedded TLS credentials)")
    reserved = {"IDF_TARGET", "SDKCONFIG", "SDKCONFIG_DEFAULTS"} if target else set()
    for value in args.definitions:
        key, sep, _ = value.partition("=")
        if not sep or not key or key.split(":")[0] in reserved:
            parser.error(f"invalid or profile-owned cache definition: {value}")
    if args.defaults and not target:
        parser.error("--defaults is only supported by ESP-IDF profiles")
    for path in args.defaults:
        if not path.is_file():
            parser.error(f"defaults file does not exist: {path}")
    definitions = [f"-D{value}" for value in args.definitions]
    if target:
        defaults = [REPO / source / "sdkconfig.defaults"]
        if target == "esp32c6":
            defaults = [REPO / "firmware" / f"sdkconfig.{mode}.defaults"
                        for mode in ("storage", "c6-lab")]
            if args.profile == "c6_mtls_lab":
                defaults.append(REPO / "firmware/sdkconfig.c6-mtls.defaults")
        defaults.extend(path.resolve() for path in args.defaults)
        configure = ["bash", str(REPO / "tools/with-idf-5.5.6.sh"), "idf.py",
                     "-C", str(REPO / source), "-B", str(build),
                     f"-DIDF_TARGET={target}", f"-DSDKCONFIG={build / 'sdkconfig'}",
                     "-DSDKCONFIG_DEFAULTS=" + ";".join(map(str, defaults)), *definitions]
        commands = [configure + ["reconfigure" if args.configure_only else "build"]]
    else:
        commands = [["cmake", "-S", str(REPO / source), "-B", str(build),
                     "-G", "Ninja", "-DCMAKE_BUILD_TYPE=Debug", *definitions]]
        if not args.configure_only:
            commands.append(["cmake", "--build", str(build)])
    for command in commands:
        print(shlex.join(command), flush=True)
        if not args.dry_run:
            result = subprocess.run(command, cwd=REPO)
            if result.returncode:
                return result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
