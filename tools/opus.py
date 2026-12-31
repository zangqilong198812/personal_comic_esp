"""Compile with the ESP32 toolchain once PlatformIO has configured it."""
Import("env")
from pathlib import Path

root = Path(env.subst("$PROJECT_DIR")) / ".pio" / "opus-1.5.2"
sources = []
for module in ("opus", "silk", "celt"):
    for line in (root / (module + "_sources.mk")).read_text().replace(chr(92)+"\n", " ").splitlines():
        key, _, files = line.partition("=")
        if key.strip() in ("OPUS_SOURCES", "SILK_SOURCES", "SILK_SOURCES_FIXED", "CELT_SOURCES"):
            sources.extend("+<" + f + ">" for f in files.split())
env.Append(CPPPATH=[str(root / "include")])
codec = env.Clone()
codec.Append(CPPDEFINES=["OPUS_BUILD", "FIXED_POINT", "DISABLE_FLOAT_API", "USE_ALLOCA", "HAVE_LRINTF"],
             CPPPATH=[str(root / p) for p in ("", "silk", "silk/fixed", "celt")])
env.Append(LIBS=[codec.BuildLibrary("$BUILD_DIR/xiph", str(root), src_filter=sources)])
