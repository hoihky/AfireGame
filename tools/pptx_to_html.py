#!/usr/bin/env python3
"""Convert any .pptx into a layout-faithful HTML slide viewer.

Reusable across projects (part of create-powerpoint skill).

Usage:
  python3 pptx_to_html.py deck.pptx
  python3 pptx_to_html.py deck.pptx -o site/deck.html
  python3 pptx_to_html.py deck.pptx -o out.html --title "My Deck" \\
      --link "Home=../index.html" --link "PPTX=./deck.pptx"

Requires: pip install python-pptx
"""

from __future__ import annotations

import argparse
import html
import json
import re
import sys
from pathlib import Path

try:
    from pptx import Presentation
    from pptx.enum.shapes import MSO_SHAPE_TYPE
    from pptx.enum.text import PP_ALIGN
except ImportError:
    print("Missing dependency: pip install python-pptx", file=sys.stderr)
    sys.exit(1)

_PAGE_NUM_RE = re.compile(r"^\d+\s*/\s*\d+$")

CANVAS_W = 1280.0
CANVAS_H = 720.0

AUTO_RECT = 1
AUTO_ROUND_RECT = 5
AUTO_OVAL = 9
AUTO_RIGHT_ARROW = 33
AUTO_LEFT_ARROW = 34
AUTO_UP_ARROW = 35
AUTO_DOWN_ARROW = 36


def _rgb_hex(rgb) -> str | None:
    try:
        return f"#{rgb[0]:02x}{rgb[1]:02x}{rgb[2]:02x}"
    except Exception:
        try:
            return f"#{str(rgb).lower()}"
        except Exception:
            return None


def rgb_of_fill(shape) -> str | None:
    try:
        fill = shape.fill
        if fill is None or fill.type is None:
            return None
        if int(fill.type) != 1:
            return None
        return _rgb_hex(fill.fore_color.rgb)
    except Exception:
        return None


def rgb_of_run(run) -> str | None:
    try:
        return _rgb_hex(run.font.color.rgb)
    except Exception:
        return None


def align_css(alignment) -> str:
    if alignment == PP_ALIGN.CENTER:
        return "center"
    if alignment == PP_ALIGN.RIGHT:
        return "right"
    return "left"


def shape_kind(shape) -> str:
    if shape.shape_type == MSO_SHAPE_TYPE.TEXT_BOX:
        return "textbox"
    if shape.shape_type != MSO_SHAPE_TYPE.AUTO_SHAPE:
        return "rect"
    try:
        auto = int(shape.auto_shape_type)
    except Exception:
        return "rect"
    return {
        AUTO_OVAL: "oval",
        AUTO_ROUND_RECT: "round",
        AUTO_RIGHT_ARROW: "arrow-right",
        AUTO_LEFT_ARROW: "arrow-left",
        AUTO_DOWN_ARROW: "arrow-down",
        AUTO_UP_ARROW: "arrow-up",
    }.get(auto, "rect")


def extract_paragraphs(shape) -> list[dict]:
    if not shape.has_text_frame:
        return []
    out: list[dict] = []
    for para in shape.text_frame.paragraphs:
        runs_out = []
        for run in para.runs:
            text = run.text or ""
            if text == "":
                continue
            size_pt = run.font.size.pt if run.font.size else None
            runs_out.append(
                {
                    "text": text,
                    "bold": bool(run.font.bold),
                    "size": size_pt,
                    "color": rgb_of_run(run),
                }
            )
        if not runs_out and (para.text or "").strip():
            runs_out.append({"text": para.text, "bold": False, "size": None, "color": None})
        if not runs_out:
            if out and out[-1].get("runs"):
                out.append({"align": align_css(para.alignment), "runs": []})
            continue
        out.append({"align": align_css(para.alignment), "runs": runs_out})
    while out and not out[-1].get("runs"):
        out.pop()
    return out


def _is_footer_line(text: str) -> bool:
    t = text.strip()
    if _PAGE_NUM_RE.match(t):
        return True
    # Common deck footers: "Name  ·  Subtitle"
    if " · " in t and len(t) < 60:
        return True
    return False


def extract_slides(prs: Presentation) -> tuple[list[dict], float, float]:
    sw = float(prs.slide_width)
    sh = float(prs.slide_height)
    slides: list[dict] = []
    for slide in prs.slides:
        nodes: list[dict] = []
        title_candidates: list[tuple[float, float, str]] = []
        for shape in slide.shapes:
            left = float(shape.left or 0)
            top = float(shape.top or 0)
            width = float(shape.width or 0)
            height = float(shape.height or 0)
            kind = shape_kind(shape)
            fill = rgb_of_fill(shape)
            paras = extract_paragraphs(shape)
            if paras:
                flat = "".join(r["text"] for p in paras for r in p["runs"]).strip()
                sizes = [r["size"] for p in paras for r in p["runs"] if r.get("size")]
                max_pt = max(sizes) if sizes else 0.0
                if flat and len(flat) <= 90 and not _is_footer_line(flat) and top < sh * 0.55:
                    score_pt = max_pt if max_pt else (28.0 if top < sh * 0.2 else 12.0)
                    title_candidates.append((-score_pt, top, flat))
            nodes.append(
                {
                    "k": kind,
                    "x": left / sw * 100.0,
                    "y": top / sh * 100.0,
                    "w": width / sw * 100.0,
                    "h": height / sh * 100.0,
                    "fill": fill,
                    "paras": paras,
                }
            )
        title_candidates.sort()
        title = title_candidates[0][2] if title_candidates else f"Slide {len(slides) + 1}"
        if any(t.upper().startswith("SECTION") for _, __, t in title_candidates):
            for _, __, t in title_candidates:
                if not t.upper().startswith("SECTION"):
                    title = t
                    break
        slides.append({"title": title, "nodes": nodes})
    return slides, sw, sh


def render_html(
    slides: list[dict],
    slide_w_emu: float,
    slide_h_emu: float,
    *,
    title: str,
    accent: str,
    links: list[tuple[str, str]],
) -> str:
    inches_w = slide_w_emu / 914400.0
    pt_to_px = CANVAS_W / inches_w / 72.0
    slides_json = json.dumps(slides, ensure_ascii=False, separators=(",", ":"))
    n = len(slides)
    toc = "\n".join(
        f'<button type="button" class="toc-item" data-i="{i}">{i + 1:02d}. {html.escape(s["title"])}</button>'
        for i, s in enumerate(slides)
    )
    link_html = " · ".join(
        f'<a href="{html.escape(url)}">{html.escape(label)}</a>' for label, url in links
    )
    safe_title = html.escape(title)
    safe_accent = html.escape(accent)

    return f"""<!DOCTYPE html>
<html lang="en">
<head>
  <meta charset="utf-8">
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <title>{safe_title} · Slides</title>
  <meta name="description" content="Layout-faithful HTML rendering of {safe_title} ({n} slides).">
  <link rel="preconnect" href="https://fonts.googleapis.com">
  <link rel="preconnect" href="https://fonts.gstatic.com" crossorigin>
  <link href="https://fonts.googleapis.com/css2?family=Inter:wght@400;600;700&display=swap" rel="stylesheet">
  <style>
    :root {{
      --bg: #0a0a0c;
      --panel: #141418;
      --border: #3a3a44;
      --text: #fafaf8;
      --muted: #b8b0a8;
      --accent: {safe_accent};
      --canvas-w: {CANVAS_W:.0f}px;
      --canvas-h: {CANVAS_H:.0f}px;
      --pt: {pt_to_px:.6f};
      --font: Inter, Calibri, system-ui, sans-serif;
    }}
    * {{ box-sizing: border-box; }}
    html, body {{ margin: 0; height: 100%; background: var(--bg); color: var(--text); font-family: var(--font); }}
    a {{ color: #f2b84b; }}
    .shell {{ display: grid; grid-template-columns: minmax(200px, 260px) 1fr; height: 100vh; }}
    .sidebar {{
      border-right: 1px solid var(--border); background: var(--panel);
      display: flex; flex-direction: column; min-height: 0;
    }}
    .sidebar-head {{ padding: 0.85rem 0.9rem; border-bottom: 1px solid var(--border); }}
    .sidebar-head h1 {{ margin: 0 0 0.3rem; font-size: 0.95rem; }}
    .sidebar-head p {{ margin: 0; font-size: 0.72rem; color: var(--muted); line-height: 1.35; }}
    .toc {{ overflow: auto; padding: 0.4rem; flex: 1; }}
    .toc-item {{
      display: block; width: 100%; text-align: left; border: 0; background: transparent;
      color: var(--muted); padding: 0.4rem 0.5rem; border-radius: 6px; cursor: pointer;
      font: inherit; font-size: 0.72rem; line-height: 1.3;
    }}
    .toc-item:hover {{ background: #1e1e24; color: var(--text); }}
    .toc-item.active {{ background: #2a2018; color: var(--accent); border-left: 3px solid var(--accent); }}
    .stage {{ display: flex; flex-direction: column; min-width: 0; min-height: 0; }}
    .toolbar {{
      display: flex; align-items: center; gap: 0.6rem; flex-wrap: wrap;
      padding: 0.55rem 0.85rem; border-bottom: 1px solid var(--border); background: var(--panel);
    }}
    .toolbar button {{
      background: #1e1e24; color: var(--text); border: 1px solid var(--border);
      border-radius: 6px; padding: 0.35rem 0.7rem; cursor: pointer; font: inherit; font-size: 0.82rem;
    }}
    .toolbar button:hover {{ border-color: var(--accent); }}
    .toolbar .counter {{ color: var(--muted); font-size: 0.82rem; margin-left: auto; }}
    .toolbar .links {{ font-size: 0.78rem; color: var(--muted); }}
    .viewport {{
      flex: 1; display: flex; align-items: center; justify-content: center;
      padding: 1rem; overflow: hidden; background: #08080a;
    }}
    .scaler {{ width: var(--canvas-w); height: var(--canvas-h); transform-origin: center center; }}
    .slide {{
      position: relative; width: var(--canvas-w); height: var(--canvas-h);
      overflow: hidden; background: #0e0e10; box-shadow: 0 16px 48px rgba(0,0,0,0.55);
    }}
    .node {{ position: absolute; overflow: hidden; }}
    .node.rect {{ border-radius: 0; }}
    .node.round {{ border-radius: 12px; }}
    .node.oval {{ border-radius: 50%; }}
    .node.arrow-right {{ clip-path: polygon(0 18%, 65% 18%, 65% 0, 100% 50%, 65% 100%, 65% 82%, 0 82%); }}
    .node.arrow-left {{ clip-path: polygon(35% 0, 35% 18%, 100% 18%, 100% 82%, 35% 82%, 35% 100%, 0 50%); }}
    .node.arrow-down {{ clip-path: polygon(18% 0, 82% 0, 82% 65%, 100% 65%, 50% 100%, 0 65%, 18% 65%); }}
    .node.arrow-up {{ clip-path: polygon(50% 0, 100% 35%, 82% 35%, 82% 100%, 18% 100%, 18% 35%, 0 35%); }}
    .node.textbox {{ background: transparent !important; overflow: visible; }}
    .node-text {{
      width: 100%; height: 100%; display: flex; flex-direction: column; justify-content: flex-start;
      padding: 0; margin: 0; white-space: pre-wrap; word-break: break-word;
    }}
    .node-text.vcenter {{ justify-content: center; }}
    .p {{ margin: 0; line-height: 1.22; }}
    .p .r {{ font-family: Calibri, var(--font); }}
    @media (max-width: 900px) {{
      .shell {{ grid-template-columns: 1fr; }}
      .sidebar {{ display: none; }}
      .sidebar.open {{ display: flex; position: fixed; inset: 0; z-index: 30; }}
    }}
  </style>
</head>
<body>
  <div class="shell">
    <aside class="sidebar" id="sidebar">
      <div class="sidebar-head">
        <h1>{safe_title}</h1>
        <p>{n} slides · layout matches PPTX. ← → or buttons to navigate.</p>
      </div>
      <nav class="toc" id="toc" aria-label="Slide list">{toc}</nav>
    </aside>
    <div class="stage">
      <div class="toolbar">
        <button type="button" id="btn-toc">Outline</button>
        <button type="button" id="btn-prev">← Prev</button>
        <button type="button" id="btn-next">Next →</button>
        <span class="counter" id="counter">1 / {n}</span>
        <span class="links">{link_html}</span>
      </div>
      <div class="viewport" id="viewport">
        <div class="scaler" id="scaler">
          <div class="slide" id="slide" aria-live="polite"></div>
        </div>
      </div>
    </div>
  </div>
  <script>
    const SLIDES = {slides_json};
    const PT = {pt_to_px:.6f};
    let idx = 0;
    const slideEl = document.getElementById('slide');
    const scaler = document.getElementById('scaler');
    const viewport = document.getElementById('viewport');
    const counterEl = document.getElementById('counter');
    const toc = document.getElementById('toc');
    const sidebar = document.getElementById('sidebar');

    function renderNode(n) {{
      const div = document.createElement('div');
      div.className = 'node ' + (n.k || 'rect');
      div.style.left = n.x + '%';
      div.style.top = n.y + '%';
      div.style.width = n.w + '%';
      div.style.height = n.h + '%';
      if (n.fill) div.style.background = n.fill;
      if (n.paras && n.paras.length) {{
        const wrap = document.createElement('div');
        wrap.className = 'node-text';
        const flat = n.paras.flatMap(p => p.runs.map(r => r.text)).join('');
        if (flat.length < 64 && (n.k === 'oval' || n.h < 22)) wrap.classList.add('vcenter');
        n.paras.forEach((p) => {{
          const row = document.createElement('p');
          row.className = 'p';
          row.style.textAlign = p.align || 'left';
          if (!p.runs.length) {{ row.innerHTML = '&nbsp;'; wrap.appendChild(row); return; }}
          p.runs.forEach((r) => {{
            const span = document.createElement('span');
            span.className = 'r';
            span.textContent = r.text;
            if (r.bold) span.style.fontWeight = '700';
            if (r.color) span.style.color = r.color;
            span.style.fontSize = ((r.size || 14) * PT) + 'px';
            row.appendChild(span);
          }});
          wrap.appendChild(row);
        }});
        div.appendChild(wrap);
      }}
      return div;
    }}

    function show(i) {{
      idx = Math.max(0, Math.min(SLIDES.length - 1, i));
      const s = SLIDES[idx];
      slideEl.innerHTML = '';
      s.nodes.forEach((n) => slideEl.appendChild(renderNode(n)));
      counterEl.textContent = (idx + 1) + ' / ' + SLIDES.length;
      toc.querySelectorAll('.toc-item').forEach((btn) => {{
        btn.classList.toggle('active', Number(btn.dataset.i) === idx);
      }});
      const active = toc.querySelector('.toc-item.active');
      if (active) active.scrollIntoView({{ block: 'nearest' }});
      history.replaceState(null, '', '#' + (idx + 1));
      fit();
    }}

    function fit() {{
      const pad = 8;
      const aw = viewport.clientWidth - pad * 2;
      const ah = viewport.clientHeight - pad * 2;
      const s = Math.max(0.2, Math.min(aw / {CANVAS_W:.0f}, ah / {CANVAS_H:.0f}));
      scaler.style.transform = 'scale(' + s + ')';
    }}

    document.getElementById('btn-prev').onclick = () => show(idx - 1);
    document.getElementById('btn-next').onclick = () => show(idx + 1);
    document.getElementById('btn-toc').onclick = () => sidebar.classList.toggle('open');
    toc.addEventListener('click', (e) => {{
      const btn = e.target.closest('.toc-item');
      if (!btn) return;
      show(Number(btn.dataset.i));
      sidebar.classList.remove('open');
    }});
    window.addEventListener('keydown', (e) => {{
      if (e.key === 'ArrowRight' || e.key === 'PageDown' || e.key === ' ') {{ e.preventDefault(); show(idx + 1); }}
      if (e.key === 'ArrowLeft' || e.key === 'PageUp') {{ e.preventDefault(); show(idx - 1); }}
      if (e.key === 'Home') show(0);
      if (e.key === 'End') show(SLIDES.length - 1);
    }});
    window.addEventListener('resize', fit);
    const hash = parseInt((location.hash || '').replace('#', ''), 10);
    show(Number.isFinite(hash) && hash >= 1 ? hash - 1 : 0);
  </script>
</body>
</html>
"""


def convert_pptx_to_html(
    pptx_path: Path,
    out_path: Path,
    *,
    title: str | None = None,
    accent: str = "#ff6a3d",
    links: list[tuple[str, str]] | None = None,
) -> int:
    """Convert PPTX → HTML. Returns slide count. Raises on privacy leak / IO errors."""
    pptx_path = pptx_path.resolve()
    out_path = out_path.resolve()
    if not pptx_path.is_file():
        raise FileNotFoundError(f"Missing PPTX: {pptx_path}")

    prs = Presentation(str(pptx_path))
    slides, sw, sh = extract_slides(prs)
    for i, s in enumerate(slides, 1):
        blob = json.dumps(s, ensure_ascii=False)
        if "/" + "Users" + "/" in blob or "/" + "home" + "/" in blob:
            raise SystemExit(f"privacy leak in slide {i}")

    deck_title = title or pptx_path.stem.replace("_", " ").replace("-", " ")
    out_path.parent.mkdir(parents=True, exist_ok=True)
    out_path.write_text(
        render_html(
            slides,
            sw,
            sh,
            title=deck_title,
            accent=accent,
            links=links or [],
        ),
        encoding="utf-8",
    )
    return len(slides)


def _parse_link(value: str) -> tuple[str, str]:
    if "=" not in value:
        raise argparse.ArgumentTypeError("link must be LABEL=URL")
    label, url = value.split("=", 1)
    label, url = label.strip(), url.strip()
    if not label or not url:
        raise argparse.ArgumentTypeError("link must be LABEL=URL")
    return label, url


def main(argv: list[str] | None = None) -> None:
    parser = argparse.ArgumentParser(
        description="Convert a PowerPoint (.pptx) to a layout-faithful HTML slide viewer."
    )
    parser.add_argument("pptx", type=Path, help="Input .pptx file")
    parser.add_argument(
        "-o",
        "--output",
        type=Path,
        default=None,
        help="Output .html path (default: <pptx-stem>.html beside the PPTX)",
    )
    parser.add_argument("--title", default=None, help="Viewer title (default: PPTX filename)")
    parser.add_argument("--accent", default="#ff6a3d", help="UI accent color hex (default: ember orange)")
    parser.add_argument(
        "--link",
        action="append",
        default=[],
        type=_parse_link,
        metavar="LABEL=URL",
        help="Toolbar link; repeatable (e.g. --link 'Home=../index.html')",
    )
    args = parser.parse_args(argv)

    out = args.output
    if out is None:
        out = args.pptx.with_suffix(".html")

    n = convert_pptx_to_html(
        args.pptx,
        out,
        title=args.title,
        accent=args.accent,
        links=list(args.link),
    )
    # Log repo-relative when possible (privacy: never print absolute home paths)
    try:
        display = out.resolve().relative_to(Path.cwd())
    except ValueError:
        display = out.name
    print(f"Wrote {display} ({n} slides, layout-faithful)")


if __name__ == "__main__":
    main()
