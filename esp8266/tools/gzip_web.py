"""Pre-compress the web UI for the ESP8266 LittleFS image.

Usage
  python3 tools/gzip_web.py           regenerate data/*.gz by hand
  pio run -t uploadfs                 runs automatically first (extra_scripts)

For every file in WEB_FILES, data/<name>.gz is (re)written with gzip -9 and a
fixed timestamp (reproducible output). The web server sends the .gz variant
with "Content-Encoding: gzip" when the browser accepts gzip and falls back to
the plain file otherwise, so both stay in data/.
"""
import gzip
import os

WEB_FILES = ("index.html", "style.css", "app.js")


def gzip_dir(data_dir):
    for name in WEB_FILES:
        src = os.path.join(data_dir, name)
        dst = src + ".gz"
        if not os.path.isfile(src):
            print("gzip_web: missing %s" % src)
            continue
        with open(src, "rb") as f:
            raw = f.read()
        packed = gzip.compress(raw, compresslevel=9, mtime=0)
        old = None
        if os.path.isfile(dst):
            with open(dst, "rb") as f:
                old = f.read()
        if old != packed:
            with open(dst, "wb") as f:
                f.write(packed)
        print("gzip_web: %-10s %6d -> %5d bytes (%d%%)" %
              (name, len(raw), len(packed), 100 * len(packed) // max(len(raw), 1)))


try:
    Import("env")  # noqa: F821 - defined when run by PlatformIO/SCons
    from SCons.Script import COMMAND_LINE_TARGETS  # noqa: E402

    if set(["buildfs", "uploadfs", "uploadfsota"]) & set(COMMAND_LINE_TARGETS):
        gzip_dir(env.subst("$PROJECT_DATA_DIR"))  # noqa: F821
except NameError:
    if __name__ == "__main__":
        gzip_dir(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data"))
