"""Limit buffered A2DP packets without editing the shared ESP-IDF installation."""

import re
from pathlib import Path

from SCons.Builder import ListEmitter

Import("env")

queue = int(env.GetProjectOption("custom_a2dp_sink_queue", "25"))
if not 1 <= queue <= 25:
    raise ValueError("custom_a2dp_sink_queue must be between 1 and 25")


def local_sink(target, source, env):
    if source[0].name != "btc_a2dp_sink.c":
        return target, source

    # IDF hard-codes 25 packets. Phone bursts can exhaust the WROOM heap
    # while the Wi-Fi dashboard is active.
    text = Path(source[0].abspath).read_text(encoding="utf-8")
    patched, matches = re.subn(
        r"(?m)^(#define MAX_OUTPUT_A2DP_SNK_FRAME_QUEUE_SZ[ \t]+)\(\d+\)",
        rf"\g<1>({queue})",
        text,
    )
    if matches != 1:
        raise RuntimeError("Unexpected ESP-IDF A2DP sink queue definition")

    path = Path(env.subst("$BUILD_DIR")) / "patched" / source[0].name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(patched, encoding="utf-8")
    return target, [env.File(str(path))]


# pioarduino compiles IDF components with StaticObject, bypassing BuildSources.
builder = env["BUILDERS"]["StaticObject"]
builder.add_emitter(".c", ListEmitter([builder.emitter[".c"], local_sink]))
