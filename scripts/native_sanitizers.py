"""
native_sanitizers.py — PlatformIO pre-build extra script for the native envs.

Builds the native unit tests with AddressSanitizer and
UndefinedBehaviorSanitizer, so a test that writes past an array, reads freed
memory, overflows a signed integer, or shifts too far fails instead of
passing by luck (e.g. the D[4] overflow into Str[0].name, PR #115).

UBSan is made fatal (-fno-sanitize-recover) so undefined behaviour fails
the test run rather than only printing a warning. Added to both compile and
link flags here because SCons routes -fsanitize into CCFLAGS only when it
comes from build_flags (see coverage_flags.py).

Set AMIDALA_NO_SANITIZERS=1 to build without them (e.g. to rule them out
when chasing a toolchain problem).
"""

Import("env")  # noqa: F821 — SCons Import
import os

if not os.environ.get("AMIDALA_NO_SANITIZERS"):
    flags = [
        "-fsanitize=address,undefined",
        "-fno-sanitize-recover=undefined",
        "-fno-omit-frame-pointer",
    ]
    env.Append(CCFLAGS=flags + ["-g"], LINKFLAGS=flags)
