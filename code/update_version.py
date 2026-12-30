"""Sync the OpenDomus release header in all project Markdown files.

(C) 2026 https://OpenDomus.de - MIT License
SPDX-License-Identifier: MIT
"""

import os
from pathlib import Path
import re

code = Path(__file__).resolve().parent
root = code.parent
license_file = root / "ausgangsbasis/opendomus-od-bus/LICENSE"
header = (code / "opendomus_version.h").read_text(encoding="utf-8")
values = dict(re.findall(r'^#define (OD_\w+) "([^"]+)"$', header, re.M))
release = f"{values['OD_VERSION']} · {values['OD_RELEASE_DATE']}"
print(f"OpenDomus {values['OD_VERSION']} ({values['OD_RELEASE_DATE']})"
      " - (C) 2026 https://OpenDomus.de - MIT License")

for folder in (code, root / "docus"):
    for path in sorted(folder.rglob("*.md")):
        original = path.read_bytes()
        newline = "\r\n" if b"\r\n" in original else "\n"
        lines = original.decode("utf-8").splitlines(keepends=True)
        link = Path(os.path.relpath(license_file, path.parent)).as_posix()
        label = "MIT License" if path.name == "blake2s_c_console_docu.md" else "MIT-Lizenz"
        notice = (f"**OpenDomus {release}** · © 2026 [OpenDomus.de](https://OpenDomus.de)"
                  f" · [{label}]({link}){newline}")
        if len(lines) > 2 and lines[2].startswith("**OpenDomus V"):
            lines[2] = notice
        else:
            lines[1:1] = [newline, notice]
        updated = "".join(lines).encode("utf-8")
        if updated != original:
            path.write_bytes(updated)
            print(f"Updated {path.relative_to(root)}")
