#!/usr/bin/env python3
"""Afire wrapper: System Architecture PPTX → docs/site HTML.

Uses the repo-local converter (no home-directory paths):

  python3 tools/pptx_to_html.py INPUT.pptx -o OUT.html

Generic copy for other projects also lives in the create-powerpoint skill scripts/.
"""

from __future__ import annotations

import importlib.util
import sys
from pathlib import Path

DOCS = Path(__file__).resolve().parent
REPO = DOCS.parent
PPTX = DOCS / "Afire_System_Architecture.pptx"
OUT = DOCS / "site" / "docs" / "afire-system-architecture.html"
CONVERTER = REPO / "tools" / "pptx_to_html.py"


def _load_converter():
    if not CONVERTER.is_file():
        raise FileNotFoundError(
            "Missing tools/pptx_to_html.py — restore from the create-powerpoint skill scripts/."
        )
    spec = importlib.util.spec_from_file_location("pptx_to_html", CONVERTER)
    if spec is None or spec.loader is None:
        raise ImportError("Cannot load tools/pptx_to_html.py")
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


def main() -> None:
    mod = _load_converter()
    n = mod.convert_pptx_to_html(
        PPTX,
        OUT,
        title="Afire System Architecture",
        accent="#ff6a3d",
        links=[
            ("Intro", "../../index.html"),
            ("Guide", "architecture-and-developer-guide.html"),
            ("PPTX", "../../Afire_System_Architecture.pptx"),
        ],
    )
    print(f"Wrote docs/site/docs/afire-system-architecture.html ({n} slides, layout-faithful)")


if __name__ == "__main__":
    main()
