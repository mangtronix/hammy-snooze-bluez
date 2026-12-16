# SPDX-License-Identifier: MPL-2.0
# Copyright (C) 2026 Michael Ang
"""The website's installer (install/ and firmware/): fm1-base's web/installer.html, filled in as its tools/make_site.py
does, in Hammy's colours. It does not offer m-bootloader, so it never touches the FM-1's own bootloader."""
import json
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
BASE = ROOT / "base"
PINK = """<style>
  :root:root:root { --bg: #fff3f7; --fg: #5a2f44; --dim: #85566c; --accent: #b02e68; --on-accent: #fff; --bad: #a3271b;
    --focus: #8a3ffc; color-scheme: light; }
</style>
</head>"""


def make(site, version):
    """install/ and firmware/ in `site`, from the release package app/build/hammy-VERSION.fwsc"""
    sys.path.insert(0, str(BASE / "tools"))
    sys.dont_write_bytecode = True
    from build import read_conf
    from make_site import product_of, strip_module
    conf = read_conf(ROOT / "app/fm1.toml")
    pkg = ROOT / f"app/build/hammy-{version}.fwsc"
    raw = pkg.read_bytes()
    product = product_of(raw)
    if not re.fullmatch(re.escape(conf["id_prefix"]) + r"\d{6}", product) or b"FELUCCA-LOADER-1" not in raw:
        sys.exit(f"installer.py: {pkg} is not a release build ({product})")
    html = (BASE / "web/installer.html").read_text(encoding="utf-8")
    lib = "\n".join(strip_module((BASE / "web" / f).read_text(encoding="utf-8"))
                    for f in ("fm1ports.js", "fm1pkg.js", "fm1ota.js"))
    meta = json.dumps({"version": version, "product": product, "pkg": f"../firmware/{pkg.name}", "backup": False,
                       "res": None, "boot": None})
    # English only: without the language button, its code and the Japanese text
    for pat in (r'  <button type="button" class="lang"[^\n]*\n', r"  ja: \{\n.*?\n  \},\n(?=  en: \{)", r' other: "[^"]*",',
                r'  \$\("lang"\)\.(?:textContent|lang) = [^\n]*\n', r'\$\("lang"\)\.addEventListener[^\n]*\n',
                r"(?<=let lang = \"en\";)[^\n]*"):
        html, n = re.subn(pat, "", html, flags=re.S if "ja:" in pat else 0)
        if not n:
            sys.exit(f"installer.py: {pat} is not in fm1-base's installer: has it changed?")
    for key, val in (("RES", ""), ("RES_JA", ""), ("NAME", conf["title"]), ("REPO", conf["repo"]),
                     ("REPO_SHORT", conf["repo"].removeprefix("https://")), ("LICENSE", conf["licence"]),
                     ("CREDITS", " " + conf["credits"])):
        html = html.replace("{{" + key + "}}", val)
    for mark, val in (("</head>", PINK), ("/*LIB*/", lib), ("/*META*/", meta), ("/*APP*/", "null")):
        if html.count(mark) != 1:
            sys.exit(f"installer.py: {mark} is not in fm1-base's installer exactly once")
        html = html.replace(mark, val)
    if re.search(r"\{\{[A-Z_]+\}\}", html):
        sys.exit("installer.py: something in fm1-base's installer is not filled in")
    if re.search(r"[\u3040-\u30ff\u4e00-\u9fff]|\"lang\"\)", html):
        sys.exit("installer.py: some of the other language is left on the install page")
    (site / "install").mkdir()
    (site / "install/index.html").write_text(html, encoding="utf-8")
    (site / "firmware").mkdir()
    shutil.copyfile(pkg, site / "firmware" / pkg.name)
    for lic in sorted((BASE / "LICENSES").glob("*.txt")):     # the packaging files from JieLi's SDK
        shutil.copyfile(lic, site / "firmware" / lic.name)
    print(f"install  {pkg.name} ({product})")
