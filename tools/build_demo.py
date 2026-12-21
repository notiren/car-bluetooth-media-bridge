"""Build the static GitHub Pages demo from the firmware's dashboard."""

from pathlib import Path
import re
import sys


def build(output):
    root = Path(__file__).resolve().parents[1]
    dashboard = root / "src/dashboard"
    source = (dashboard / "dashboard_page.h").read_text(encoding="utf-8")
    head, body = re.findall(r'R"HTML\((.*?)\)HTML"', source, re.S)
    settings = (dashboard / "settings_page.cpp").read_text(encoding="utf-8")
    css = settings.split('h += F("<style>"')[1].split("</style>")[0]
    css = "".join(re.findall(r'"([^"]*)"', css))
    name = "BMW K-CAN Simulator"
    html = head + name + '"><title>' + name + body
    html = html.replace('href="/settings"', 'href="#settings"')
    html = html.replace('"v"+d.ver', 'd.ver').replace("localStorage.", "localStorage.bridgeDemo_")
    html = html.replace("</style>", ".r{white-space:normal;overflow-wrap:anywhere}</style>")
    html = html.replace("fetch(", "simulate(")
    demo = (root / "tools/demo.js").read_text(encoding="utf-8")
    html = html.replace("<script>", "<script>\n" + demo.replace("/* SETTINGS_CSS */", css) + "\n")
    output.mkdir(parents=True, exist_ok=True)
    (output / "index.html").write_text(html, encoding="utf-8")


if __name__ == "__main__":
    build(Path(sys.argv[1]))
