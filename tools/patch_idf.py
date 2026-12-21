"""Apply build-local ESP-IDF overrides without editing the shared SDK sources."""

import re
from pathlib import Path

from SCons.Builder import ListEmitter

Import("env")

queue = int(env.GetProjectOption("custom_a2dp_sink_queue", "25"))
compact = env.GetProjectOption("custom_compact_idf", "no") == "yes"
if not 1 <= queue <= 25:
    raise ValueError("custom_a2dp_sink_queue must be between 1 and 25")

patch_dir = Path(env.subst("$BUILD_DIR")) / "patched"
if compact and not env.IsCleanTarget():
    # IDF enables both A2DP roles together. Override only the transmit side.
    header = patch_dir / "common" / "bt_target.h"
    header.parent.mkdir(parents=True, exist_ok=True)
    header.write_text(
        """#pragma once
#include_next "common/bt_target.h"

#if !BTC_AV_SINK_INCLUDED || !BTC_AV_SRC_INCLUDED || !SBC_DEC_INCLUDED
#error "Unexpected Bluedroid A2DP configuration"
#endif
#undef BTC_AV_SRC_INCLUDED
#define BTC_AV_SRC_INCLUDED FALSE
#undef SBC_ENC_INCLUDED
#define SBC_ENC_INCLUDED FALSE

// bta_av_co_audio_delay forwards peer delay reports even without a source.
#define btc_source_report_delay_value(delay) ((void)(delay))
""",
        encoding="utf-8",
    )


def local_idf(target, source, env):
    if compact:
        path = Path(source[0].abspath).as_posix()
        if "/bt/host/bluedroid/" in path:
            env.PrependUnique(CPPPATH=[str(patch_dir)])
        elif path.endswith("/lwip/src/core/dns.c"):
            env.AppendUnique(CPPDEFINES=[("DNS_TABLE_SIZE", 1)])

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

    # Keep the quoted include out of the source directory so #include_next
    # reaches IDF's header instead of finding our wrapper a second time.
    path = patch_dir / "src" / source[0].name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(patched, encoding="utf-8")
    return target, [env.File(str(path))]


# pioarduino compiles IDF components with StaticObject, bypassing BuildSources.
builder = env["BUILDERS"]["StaticObject"]
builder.add_emitter(".c", ListEmitter([builder.emitter[".c"], local_idf]))
