"""
native_macos_sdk.py — PlatformIO pre-build extra script for the native envs.

On macOS the native test build needs the Command Line Tools SDK as its
sysroot to find the C++ standard library headers. That flag must not reach
other hosts: CI runs the native tests on Linux, where the path doesn't
exist. So it's added here, only on macOS, instead of in build_flags.
"""

Import("env")  # noqa: F821 — SCons Import
import sys

MACOS_SDK = "/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk"

if sys.platform == "darwin":
    env.Append(
        CCFLAGS=["-isysroot", MACOS_SDK],
        LINKFLAGS=["-isysroot", MACOS_SDK],
    )
