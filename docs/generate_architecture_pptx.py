#!/usr/bin/env python3
"""Afire System Architecture — diagram-first professional deck.

Ember theme, large type, subsystem deep-dives (reusable create-powerpoint skill).
No absolute machine paths, usernames, or secrets in slide text or document metadata.
"""

from __future__ import annotations

from pathlib import Path

from pptx import Presentation
from pptx.dml.color import RGBColor
from pptx.enum.shapes import MSO_SHAPE
from pptx.enum.text import PP_ALIGN
from pptx.util import Inches, Pt

_DOCS_DIR = Path(__file__).resolve().parent
OUT = _DOCS_DIR / "Afire_System_Architecture.pptx"
OUT_LOG = "docs/Afire_System_Architecture.pptx"  # repo-relative only — never print absolute paths

C = {
    "bg": RGBColor(0x0E, 0x0E, 0x10),
    "panel": RGBColor(0x1A, 0x1A, 0x1F),
    "panel2": RGBColor(0x24, 0x24, 0x2C),
    "panel3": RGBColor(0x2C, 0x2C, 0x36),
    "border": RGBColor(0x4A, 0x4A, 0x54),
    "text": RGBColor(0xFA, 0xFA, 0xF8),
    "muted": RGBColor(0xB8, 0xB0, 0xA8),
    "accent": RGBColor(0xFF, 0x6A, 0x3D),
    "accent2": RGBColor(0xF2, 0xB8, 0x4B),
    "accent3": RGBColor(0x3D, 0x9B, 0x8F),
    "accent4": RGBColor(0x6B, 0x8C, 0xFF),
    "white": RGBColor(0xFF, 0xFF, 0xFF),
    "code": RGBColor(0x14, 0x12, 0x10),
}

prs = Presentation()
prs.slide_width = Inches(13.333)
prs.slide_height = Inches(7.5)
TOTAL = 48
_page = 0


def style(run, size, *, bold=False, color=None, font="Calibri"):
    run.font.size = Pt(size)
    run.font.bold = bold
    run.font.name = font
    run.font.color.rgb = color or C["text"]


def bg(slide):
    sh = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, 0, 0, prs.slide_width, prs.slide_height)
    sh.fill.solid()
    sh.fill.fore_color.rgb = C["bg"]
    sh.line.fill.background()
    tree = slide.shapes._spTree
    el = sh._element
    tree.remove(el)
    tree.insert(2, el)


def fl(shape, fill, border=None):
    shape.fill.solid()
    shape.fill.fore_color.rgb = fill
    if border is None:
        shape.line.fill.background()
    else:
        shape.line.color.rgb = border


def label(slide, left, top, width, height, text, size, *, bold=False, color=None, align=PP_ALIGN.LEFT, font="Calibri"):
    box = slide.shapes.add_textbox(left, top, width, height)
    tf = box.text_frame
    tf.word_wrap = True
    p = tf.paragraphs[0]
    p.alignment = align
    r = p.add_run()
    r.text = text
    style(r, size, bold=bold, color=color or C["text"], font=font)
    return box


def footer(slide, n):
    label(slide, Inches(0.65), Inches(7.08), Inches(9), Inches(0.28), "Afire  ·  System Architecture", 12, color=C["muted"])
    box = slide.shapes.add_textbox(Inches(11.2), Inches(7.08), Inches(1.5), Inches(0.28))
    p = box.text_frame.paragraphs[0]
    p.alignment = PP_ALIGN.RIGHT
    r = p.add_run()
    r.text = f"{n}  /  {TOTAL}"
    style(r, 12, color=C["muted"])


def content(title: str):
    global _page
    _page += 1
    slide = prs.slides.add_slide(prs.slide_layouts[6])
    bg(slide)
    bar = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, 0, 0, prs.slide_width, Inches(0.1))
    fl(bar, C["accent"])
    label(slide, Inches(0.65), Inches(0.28), Inches(12), Inches(0.55), title, 28, bold=True, color=C["white"])
    ul = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, Inches(0.65), Inches(0.95), Inches(1.4), Inches(0.07))
    fl(ul, C["accent"])
    footer(slide, _page)
    return slide


def section(num: str, title: str, subtitle: str):
    global _page
    _page += 1
    slide = prs.slides.add_slide(prs.slide_layouts[6])
    bg(slide)
    left = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, 0, 0, Inches(0.22), prs.slide_height)
    fl(left, C["accent"])
    label(slide, Inches(0.9), Inches(2.35), Inches(11), Inches(0.4), f"SECTION  {num}", 15, bold=True, color=C["accent"])
    label(slide, Inches(0.9), Inches(2.9), Inches(11.5), Inches(0.9), title, 40, bold=True, color=C["white"])
    label(slide, Inches(0.9), Inches(4.0), Inches(11.5), Inches(0.6), subtitle, 20, color=C["muted"])
    footer(slide, _page)
    return slide


def box(slide, left, top, width, height, title, subtitle="", *, fill=None, accent=None, title_size=16, sub_size=13):
    fill = fill or C["panel2"]
    sh = slide.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, left, top, width, height)
    fl(sh, fill, C["border"])
    sh.adjustments[0] = 0.12
    if accent is not None:
        strip = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, left, top, Inches(0.1), height)
        fl(strip, accent)
    if subtitle:
        label(slide, left + Inches(0.12), top + Inches(0.18), width - Inches(0.22), Inches(0.38), title, title_size, bold=True, color=C["white"], align=PP_ALIGN.CENTER)
        label(slide, left + Inches(0.12), top + Inches(0.55), width - Inches(0.22), height - Inches(0.65), subtitle, sub_size, color=C["muted"], align=PP_ALIGN.CENTER)
    else:
        cy = top + (height - Inches(0.4)) / 2
        label(slide, left + Inches(0.1), cy, width - Inches(0.2), Inches(0.45), title, title_size, bold=True, color=C["white"], align=PP_ALIGN.CENTER)
    return sh


def lane(slide, left, top, width, height, title, *, accent=None):
    sh = slide.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, left, top, width, height)
    fl(sh, C["panel"], C["border"])
    sh.adjustments[0] = 0.06
    hdr = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, left, top, width, Inches(0.42))
    fl(hdr, accent or C["accent"])
    label(slide, left + Inches(0.15), top + Inches(0.06), width - Inches(0.3), Inches(0.32), title, 14, bold=True, color=C["white"])
    return sh


def h_arrow(slide, left, top, width=Inches(0.4)):
    a = slide.shapes.add_shape(MSO_SHAPE.RIGHT_ARROW, left, top, width, Inches(0.26))
    fl(a, C["accent"])
    return a


def v_arrow(slide, left, top, height=Inches(0.35)):
    a = slide.shapes.add_shape(MSO_SHAPE.DOWN_ARROW, left, top, Inches(0.26), height)
    fl(a, C["accent"])
    return a


def caption(slide, text):
    label(slide, Inches(0.65), Inches(6.55), Inches(12), Inches(0.4), text, 15, color=C["muted"])


def bullets(slide, left, top, width, height, items, size=19, gap=14):
    box_ = slide.shapes.add_textbox(left, top, width, height)
    tf = box_.text_frame
    tf.word_wrap = True
    for i, item in enumerate(items):
        p = tf.paragraphs[0] if i == 0 else tf.add_paragraph()
        r = p.add_run()
        r.text = item
        style(r, size, color=C["text"])
        p.space_after = Pt(gap)


def band(slide, y, title, body, accent):
    sh = slide.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, Inches(0.7), Inches(y), Inches(11.9), Inches(1.1))
    fl(sh, C["panel"], C["border"])
    sh.adjustments[0] = 0.08
    strip = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, Inches(0.7), Inches(y), Inches(0.12), Inches(1.1))
    fl(strip, accent)
    label(slide, Inches(1.15), Inches(y + 0.3), Inches(2.8), Inches(0.5), title, 20, bold=True, color=C["accent2"])
    label(slide, Inches(4.1), Inches(y + 0.32), Inches(8.1), Inches(0.5), body, 17, color=C["muted"])


def process_row(slide, steps, y=1.6, h=3.0):
    n = len(steps)
    start = 0.55
    usable = 12.2
    arrow_w = 0.18 if n >= 6 else 0.28
    w = (usable - (n - 1) * arrow_w) / n
    for i, (num, title, sub, acc) in enumerate(steps):
        x = start + i * (w + arrow_w)
        sh = slide.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, Inches(x), Inches(y), Inches(w), Inches(h))
        fl(sh, C["panel"], C["border"])
        sh.adjustments[0] = 0.1
        bw = min(0.65, w * 0.45)
        badge = slide.shapes.add_shape(MSO_SHAPE.OVAL, Inches(x + w / 2 - bw / 2), Inches(y + 0.25), Inches(bw), Inches(bw))
        fl(badge, acc)
        label(slide, Inches(x + w / 2 - bw / 2), Inches(y + 0.35), Inches(bw), Inches(0.45), num, 16 if n >= 6 else 18, bold=True, color=C["white"], align=PP_ALIGN.CENTER)
        label(slide, Inches(x + 0.06), Inches(y + 1.1), Inches(w - 0.12), Inches(0.45), title, 14 if n >= 6 else 17, bold=True, color=C["white"], align=PP_ALIGN.CENTER)
        label(slide, Inches(x + 0.06), Inches(y + 1.65), Inches(w - 0.12), Inches(1.1), sub, 12 if n >= 6 else 13, color=C["muted"], align=PP_ALIGN.CENTER)
        if i < n - 1:
            h_arrow(slide, Inches(x + w + 0.01), Inches(y + h / 2 - 0.1), Inches(max(arrow_w - 0.04, 0.12)))


# ── build ───────────────────────────────────────────────────────────────────

def build():
    global _page
    _page = 0

    # Title
    _page += 1
    slide = prs.slides.add_slide(prs.slide_layouts[6])
    bg(slide)
    left = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, 0, 0, Inches(0.22), prs.slide_height)
    fl(left, C["accent"])
    panel = slide.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, Inches(0.7), Inches(1.55), Inches(11.9), Inches(4.3))
    fl(panel, C["panel"], C["border"])
    panel.adjustments[0] = 0.06
    label(slide, Inches(1.15), Inches(1.9), Inches(11), Inches(0.35), "ENGINEERING OVERVIEW  ·  2026", 14, bold=True, color=C["accent2"])
    label(slide, Inches(1.15), Inches(2.45), Inches(11), Inches(1.1), "Afire System Architecture", 46, bold=True, color=C["white"])
    label(slide, Inches(1.15), Inches(3.8), Inches(11), Inches(1.4),
          "Renderer · ECS · cameras · tilemaps · gameplay systems\nAI-native authoring · Studio",
          18, color=C["muted"])
    footer(slide, _page)

    s = content("Agenda")
    bullets(s, Inches(0.75), Inches(1.2), Inches(12), Inches(5.6), [
        "01–02    Ecosystem · game loop & data path",
        "03       Foundation — Vulkan, materials, ECS, input, tilemaps",
        "04       Gameplay — GUI, sprites, animation, VFX, game AI",
        "05–07    Physics · world presentation · audio",
        "08–10    Asset pipeline · AfireEditor · build / demos",
        "11–12    C# / Studio · AI-native authoring",
        "13       Takeaways",
    ], size=20, gap=14)

    # ═══ 01 Ecosystem & runtime ═══
    section("01", "Ecosystem & runtime", "One simulation truth. Many hosts.")

    s = content("System context")
    box(s, Inches(4.85), Inches(3.05), Inches(3.6), Inches(1.5), "AfireEngine", "C++23 · Vulkan · ECS", fill=C["panel3"], accent=C["accent"], title_size=20, sub_size=14)
    box(s, Inches(4.85), Inches(1.3), Inches(3.6), Inches(1.15), "Assets / Content", "glTF · scenes · audio · VFX", fill=C["panel2"], accent=C["accent2"], title_size=16, sub_size=13)
    box(s, Inches(0.65), Inches(2.2), Inches(3.3), Inches(1.35), "C++ Game", "links AfireEngine", fill=C["panel2"], accent=C["accent2"], title_size=17, sub_size=13)
    box(s, Inches(9.35), Inches(2.2), Inches(3.3), Inches(1.35), "C# Game", "AfireScriptHost", fill=C["panel2"], accent=C["accent3"], title_size=17, sub_size=13)
    box(s, Inches(0.65), Inches(4.6), Inches(3.3), Inches(1.35), "AfireDemo", "33 teaching modes", fill=C["panel2"], accent=C["accent4"], title_size=17, sub_size=13)
    box(s, Inches(9.35), Inches(4.6), Inches(3.3), Inches(1.35), "Afire Studio", "Avalonia + NativeHost", fill=C["panel2"], accent=C["accent"], title_size=17, sub_size=13)
    v_arrow(s, Inches(6.5), Inches(2.45), Inches(0.55))
    h_arrow(s, Inches(4.0), Inches(3.55))
    la = s.shapes.add_shape(MSO_SHAPE.LEFT_ARROW, Inches(8.5), Inches(3.55), Inches(0.42), Inches(0.26))
    fl(la, C["accent"])
    caption(s, "Studio & Agent accelerate authoring — they never replace public C++ / C# game APIs.")

    s = content("Three products, one contract")
    for i, (t, lines, acc) in enumerate([
        ("afire", ["Public C++ API", "Vulkan renderer", "ECS + subsystems", "Demos & docs"], C["accent"]),
        ("afire-sharp", ["AfireInterop", "Afire.Bindings", "AfireScriptHost", "Catalog codegen"], C["accent2"]),
        ("afire-studio", ["Avalonia UI", "Sastrugi docking", "NativeHost ABI", "Optional Agent"], C["accent3"]),
    ]):
        x = 0.7 + i * 4.15
        lane(s, Inches(x), Inches(1.35), Inches(3.95), Inches(4.85), t.upper(), accent=acc)
        for j, line in enumerate(lines):
            box(s, Inches(x + 0.25), Inches(2.0 + j * 0.95), Inches(3.45), Inches(0.8), line, fill=C["panel2"], title_size=17)

    s = content("Layered runtime view")
    layers = [
        (C["accent"], "Application", "IGame — your C++ or C# simulation & render hooks"),
        (C["accent2"], "Engine façade", "Engine loop · IEngineContext · FrameTiming · input"),
        (C["accent3"], "Simulation", "GameWorld · components · physics · AI · audio"),
        (C["accent4"], "Frame data", "Scene queries · LitSceneSubmitter · SceneRenderParams"),
        (C["accent"], "Presentation", "IFramePresenter · VulkanRenderer · swapchain"),
    ]
    for i, (acc, title, sub) in enumerate(layers):
        y = 1.3 + i * 1.0
        sh = s.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, Inches(1.2), Inches(y), Inches(10.9), Inches(0.88))
        fl(sh, C["panel"], C["border"])
        sh.adjustments[0] = 0.1
        strip = s.shapes.add_shape(MSO_SHAPE.RECTANGLE, Inches(1.2), Inches(y), Inches(0.14), Inches(0.88))
        fl(strip, acc)
        label(s, Inches(1.6), Inches(y + 0.12), Inches(3.2), Inches(0.35), title, 18, bold=True, color=C["accent2"])
        label(s, Inches(4.9), Inches(y + 0.22), Inches(6.8), Inches(0.45), sub, 16, color=C["muted"])

    s = content("Interface contracts")
    box(s, Inches(0.7), Inches(1.5), Inches(3.7), Inches(2.3), "IGame", "OnAttach · OnUpdate\nOnRender · OnDetach", fill=C["panel2"], accent=C["accent"], title_size=20, sub_size=15)
    box(s, Inches(4.8), Inches(1.5), Inches(3.7), Inches(2.3), "IEngineContext", "Input · sizes\nSetSceneRenderParams", fill=C["panel2"], accent=C["accent2"], title_size=20, sub_size=15)
    box(s, Inches(8.9), Inches(1.5), Inches(3.7), Inches(2.3), "IFramePresenter", "PresentFrame\nno Vulkan in games", fill=C["panel2"], accent=C["accent3"], title_size=20, sub_size=15)
    box(s, Inches(2.5), Inches(4.4), Inches(8.3), Inches(1.6), "SceneRenderParams  (data contract)", "Draws · lights · sprites · particles · screen UI · textures", fill=C["panel3"], accent=C["accent4"], title_size=18, sub_size=15)
    v_arrow(s, Inches(6.5), Inches(3.85), Inches(0.5))

    # ═══ 02 Game loop ═══
    section("02", "Game loop & data path", "Poll → Update → Render → Present")

    s = content("One frame — left to right")
    process_row(s, [
        ("1", "Poll", "GLFW events", C["accent"]),
        ("2", "Time", "FrameTiming", C["accent2"]),
        ("3", "Update", "OnUpdate", C["accent3"]),
        ("4", "Render", "OnRender", C["accent4"]),
        ("5", "Present", "Vulkan swap", C["accent"]),
    ])
    caption(s, "Identical loop for demos, C++ games, C# ScriptHost, and Studio viewport frames.")

    s = content("Inside OnUpdate — fan out")
    box(s, Inches(5.1), Inches(1.35), Inches(3.1), Inches(1.0), "OnUpdate", fill=C["panel3"], accent=C["accent"], title_size=18)
    v_arrow(s, Inches(6.5), Inches(2.4), Inches(0.35))
    for x, t in ((0.7, "Physics"), (3.7, "Gameplay"), (6.7, "SimulateGameAi"), (9.7, "ECS tick")):
        box(s, Inches(x), Inches(2.9), Inches(2.7), Inches(1.15), t, fill=C["panel2"], accent=C["accent2"], title_size=16)
    v_arrow(s, Inches(6.5), Inches(4.15), Inches(0.35))
    box(s, Inches(3.2), Inches(4.6), Inches(6.9), Inches(1.2), "World mutated — Scene queries ready for render", fill=C["panel3"], accent=C["accent3"], title_size=16)

    s = content("ECS → GPU pipeline")
    for i, (t, acc) in enumerate([
        ("GameObject\n+ Components", C["accent"]),
        ("Scene\nForEach*", C["accent2"]),
        ("LitScene\nSubmitter", C["accent3"]),
        ("SceneRender\nParams", C["accent4"]),
        ("Vulkan\nRenderer", C["accent"]),
    ]):
        x = 0.55 + i * 2.55
        a, b = t.split("\n")
        box(s, Inches(x), Inches(2.5), Inches(2.3), Inches(1.8), a, b, fill=C["panel2"], accent=acc, title_size=16, sub_size=14)
        if i < 4:
            h_arrow(s, Inches(x + 2.32), Inches(3.25))
    caption(s, "Scene never owns entities. Params never own Vulkan — pure description.")

    s = content("Blessed lit submit path")
    lane(s, Inches(0.65), Inches(1.3), Inches(7.5), Inches(5.2), "Game (OnRender)", accent=C["accent"])
    for i, t in enumerate(["LitSceneSubmitOptions", "WithDirectionalLight / time", "SubmitLit(context, VP, cam, opts)", "or SubmitLitWithCamera(opts)"]):
        box(s, Inches(1.0), Inches(1.95 + i * 1.0), Inches(6.7), Inches(0.8), t, fill=C["panel2"], accent=C["accent2"], title_size=16)
    lane(s, Inches(8.4), Inches(1.3), Inches(4.2), Inches(5.2), "Engine", accent=C["accent3"])
    for i, t in enumerate(["Collect draws", "Collect lights", "Pack textures", "Sanitize", "Present"]):
        box(s, Inches(8.7), Inches(1.95 + i * 0.85), Inches(3.6), Inches(0.7), t, fill=C["panel2"], accent=C["accent3"], title_size=15)

    # ═══ 03 Foundation systems (before GUI) ═══
    section("03", "Foundation systems", "Vulkan · materials · ECS · input · tilemaps — before product UI")

    # --- Vulkan / frame graph ---
    s = content("Vulkan renderer — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "VulkanRenderer is the default IFramePresenter — games never touch Vulkan",
        "OnRender fills SceneRenderParams; PresentFrame → DrawFrame records the graph",
        "Two frames in flight; acquire → upload → RecordSceneCommandBuffer → submit → present",
        "Pass ownership split: shadows, HDR opaque, water, sprites, particles, UI, ImGui",
        "Same graph for demos, C++ games, C# ScriptHost, and Studio viewport",
    ], size=19, gap=14)

    s = content("Frame graph — pass order")
    for i, (num, t, sub, acc) in enumerate([
        ("1", "Uploads", "textures · fonts", C["accent"]),
        ("2", "Shadows", "punctual → CSM", C["accent2"]),
        ("3", "HDR scene", "opaque · water · FX", C["accent3"]),
        ("4", "SSAO", "optional post", C["accent4"]),
        ("5", "Tonemap", "ACES → swapchain", C["accent"]),
        ("6", "UI / ImGui", "LDR present pass", C["accent2"]),
    ]):
        x = 0.5 + i * 2.15
        box(s, Inches(x), Inches(2.0), Inches(2.0), Inches(3.1), f"{num}  {t}", sub, fill=C["panel2"], accent=acc, title_size=15, sub_size=13)
        if i < 5:
            h_arrow(s, Inches(x + 2.0), Inches(3.4), Inches(0.15))
    caption(s, "Inside HDR: opaque+sky → optional opaque snapshot → water → transparent → tilemaps/sprites → particles.")

    s = content("HDR scene — sub-stages")
    for i, (t, sub, acc) in enumerate([
        ("Opaque + sky", "VulkanSceneOpaquePass · lit meshes", C["accent"]),
        ("Opaque snapshot", "scratch color/depth for water / transmission", C["accent2"]),
        ("Water", "Gerstner · refraction · CSM receive", C["accent3"]),
        ("Transparent", "transmission samples binding 13", C["accent4"]),
        ("Tilemaps / sprites", "VulkanTilemapPass · SpritePass", C["accent"]),
        ("Particles", "additive billboards", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=18, sub_size=14)

    s = content("SceneRenderParams — data contract")
    for i, (t, sub, acc) in enumerate([
        ("draws / skin", "SceneDrawItem · joint palette", C["accent"]),
        ("Lights", "sun · point 256 · spot 128", C["accent2"]),
        ("Textures", "16 RGBA8 + 8 HDR layers", C["accent3"]),
        ("2D / VFX", "sprites · particles · tilemaps", C["accent4"]),
        ("Screen UI", "rects · texts · 3 paint layers", C["accent"]),
        ("Sanitize()", "clamp lighting / SSAO / fog", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=18, sub_size=14)

    # --- Materials & PBR ---
    s = content("Materials & PBR — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "MaterialComponent drives shading model, tint, PBR scalars, emissive, map binds",
        "Lit PBR (GGX + Fresnel) and Toon/Cel in scene.frag via SceneShadingModel",
        "Maps: base color · normal · ORM (R occl / G rough / B metal) · emissive",
        "ApplyMaterialComponentToSceneDrawItem resolves textures into sceneTextures layers",
        "Blessed path: world.Rendering().SubmitLit* — FillLit for custom editor patches",
    ], size=19, gap=14)

    s = content("Materials — lit submit path")
    process_row(s, [
        ("1", "Material", "ECS component", C["accent"]),
        ("2", "Collect", "LitSceneSubmitter", C["accent2"]),
        ("3", "Resolve", "texture layers", C["accent3"]),
        ("4", "DrawItem", "PBR + shadows", C["accent4"]),
        ("5", "GPU", "scene.frag", C["accent"]),
    ], y=1.5, h=3.3)
    caption(s, "SceneLightingSetup / LitSceneSubmitOptions set sun, ambient, time, sprite sort — without hand-building draw lists.")

    s = content("Lighting & shadow participation")
    for i, (t, sub, acc) in enumerate([
        ("Directional", "CSM atlas + PCF · sun on params", C["accent"]),
        ("Punctual", "spot atlas · point depth array", C["accent2"]),
        ("Profiles", "Outdoor / Interior / Night…", C["accent3"]),
        ("Per-draw flags", "cast / receive on SceneDrawItem", C["accent4"]),
        ("Material override", "SetShadowCast / ReceiveOverride", C["accent"]),
        ("SSAO + tonemap", "optional AO → ACES LDR", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=17, sub_size=14)

    # --- ECS / GameWorld / Scene ---
    s = content("ECS / GameWorld / Scene — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "GameWorld owns GameObjects; each object holds a closed set of GameComponents",
        "Not EnTT archetypes — UpdateGameObjects walks objects and dispatches OnUpdate",
        "Scene is a query façade (ForEachDrawable / lights / UI / particles) — never owns entities",
        "Simulation mutates world; render samples into immutable SceneRenderParams",
        "Facets: Assets, Rendering, physics, AI — accessed via world.Assets() / Rendering()…",
    ], size=19, gap=14)

    s = content("ECS — ownership diagram")
    box(s, Inches(4.9), Inches(1.35), Inches(3.5), Inches(1.2), "GameWorld", "create · destroy · Update", fill=C["panel3"], accent=C["accent"], title_size=18, sub_size=13)
    v_arrow(s, Inches(6.5), Inches(2.55), Inches(0.35))
    box(s, Inches(4.9), Inches(3.0), Inches(3.5), Inches(1.15), "GameObject", "name · hierarchy · matrix", fill=C["panel2"], accent=C["accent2"], title_size=17, sub_size=13)
    v_arrow(s, Inches(6.5), Inches(4.15), Inches(0.3))
    for i, t in enumerate(["Transform", "Mesh / Skin", "Material", "Lights / UI…"]):
        box(s, Inches(0.7 + i * 3.15), Inches(4.6), Inches(3.0), Inches(1.15), t, fill=C["panel2"], accent=C["accent3"], title_size=15)
    caption(s, "ComponentKind enum (~141 types). Signals (EmitSignal / OnSignal) decouple siblings.")

    s = content("Scene load · serialize · async assets")
    for i, (t, sub, acc) in enumerate([
        ("Scene files", ".afirescene · SceneSerializer", C["accent"]),
        ("WorldAssets", "register · sync load · Pump", C["accent2"]),
        ("Async glTF", "priority · cancel · main-thread Pump", C["accent3"]),
        ("Facets", "Assets · Rendering · physics…", C["accent4"]),
        ("Spatial policy", "frustum cull iterators", C["accent"]),
        ("Instance ledger", "multi-map / campaign loads", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=18, sub_size=14)

    # --- Input & camera ---
    s = content("Input & camera — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "Window + GlfwInput owned by Engine; exposed via IEngineContext (no GLFW in games)",
        "Semantic actions: InputActionMapComponent + PlayerInputComponent for gameplay polling",
        "3D: FlyCamera helper, CameraComponent, SpringArm3D, CameraFollow3D",
        "2D: Camera2D / Camera2DComponent + Camera2DRig (follow, look-ahead, bounds, shake)",
        "UI input routed separately via UiInputRouter — ImGui can capture mouse/keyboard",
    ], size=19, gap=14)

    s = content("Input stack")
    process_row(s, [
        ("1", "Window", "GLFW surface", C["accent"]),
        ("2", "GlfwInput", "keys · mouse · pad", C["accent2"]),
        ("3", "IEngineContext", "poll API", C["accent3"]),
        ("4", "Action map", "semantic binds", C["accent4"]),
        ("5", "PlayerInput", "per-frame state", C["accent"]),
    ], y=1.5, h=3.3)
    caption(s, "Wire ImGui platform callbacks after GlfwInput::WireToWindow when tools are enabled.")

    s = content("Camera systems")
    lane(s, Inches(0.65), Inches(1.3), Inches(5.9), Inches(5.2), "3D", accent=C["accent"])
    lane(s, Inches(6.8), Inches(1.3), Inches(5.85), Inches(5.2), "2D", accent=C["accent3"])
    for i, t in enumerate(["FlyCamera (demo helper)", "CameraComponent (main)", "SpringArm3D orbit", "CameraFollow3D chase"]):
        box(s, Inches(1.0), Inches(1.95 + i * 1.0), Inches(5.2), Inches(0.8), t, fill=C["panel2"], accent=C["accent2"], title_size=16)
    for i, t in enumerate(["Camera2D / Camera2DComponent", "Camera2DRig follow + zoom", "ScreenShake trauma", "Ortho VP for SubmitLit"]):
        box(s, Inches(7.15), Inches(1.95 + i * 1.0), Inches(5.15), Inches(0.8), t, fill=C["panel2"], accent=C["accent3"], title_size=16)

    # --- Tilemaps & 2D levels ---
    s = content("Tilemaps & 2D levels — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "Multi-layer grids + shared Tileset (atlas, TileDefinition, collision, path flags)",
        "Render via VulkanTilemapPass inside HDR scene (with FillLit / SubmitLit)",
        "TMX / .afiremap import through TilemapMapSourceComponent + TmxImporter",
        "TilemapCollider2DComponent bakes static shapes for PhysicsWorld2D",
        "Portals & campaigns: LevelPortal + LevelTransitionDirector / LevelMapRuntime",
    ], size=19, gap=14)

    s = content("Tilemap — data flow")
    process_row(s, [
        ("1", "TMX", "TmxImporter", C["accent"]),
        ("2", "Tilemap", "layers · cells", C["accent2"]),
        ("3", "FillLit", "collect draws", C["accent3"]),
        ("4", "GPU", "TilemapPass", C["accent4"]),
        ("5", "Physics", "collider bake", C["accent"]),
    ], y=1.5, h=3.3)
    caption(s, "Grid origin bottom-left; TMX CSV rows flipped so Tiled top → high Y in Afire.")

    s = content("Levels — collision, nav, portals")
    for i, (t, sub, acc) in enumerate([
        ("Collision bake", "TilemapCollider2D · contributeCollision", C["accent"]),
        ("Gameplay grid", "walkability · GridPathfinder", C["accent2"]),
        ("Object layers", "markers → prefab spawn", C["accent3"]),
        ("LevelPortal", "target scene + spawn name", C["accent4"]),
        ("Transition", "fade · load · persist player", C["accent"]),
        ("LevelMapRuntime", "colliders + bind per instance", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=17, sub_size=14)

    # ═══ 04 Gameplay subsystems ═══
    section("04", "Gameplay subsystems", "GUI · sprites · animation · VFX · game AI")

    # --- GUI ---
    s = content("GUI system — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "Retained-mode UI under afire/ui/ — measure, arrange, paint, hit-test",
        "Primary stack for shipped menus and AfireEditor chrome",
        "Optional Dear ImGui backend for tools (AFIRE_ENABLE_IMGUI)",
        "Paints into SceneRenderParams screen rects / texts — same Vulkan present",
        "Abstract Factory: AfireUiControlsFactory vs DearImguiControlsFactory",
    ], size=19, gap=16)

    s = content("GUI — layered block diagram")
    gui_layers = [
        ("UiCanvasComponent (ECS)", "roots the retained tree on an entity"),
        ("IUiElement tree", "Panel · Button · List · TreeView · DockWorkspace…"),
        ("UiSystem + IUiBackend", "ProcessInput / Paint · preferred toolkit"),
        ("AfireUiRenderer", "IUiRenderer → UiPaintContext → screen draws"),
        ("SceneRenderParams", "screenRects / screenTexts → Vulkan UI pass"),
    ]
    for i, (t, sub) in enumerate(gui_layers):
        y = 1.3 + i * 0.95
        box(s, Inches(1.8), Inches(y), Inches(9.7), Inches(0.8), f"{t}  —  {sub}", fill=C["panel2"], accent=C["accent"] if i == 0 else C["accent2"], title_size=15)
        if i < 4:
            v_arrow(s, Inches(6.5), Inches(y + 0.8), Inches(0.15))

    s = content("GUI — frame integration")
    process_row(s, [
        ("1", "Input", "ProcessUiCanvases\nInput", C["accent"]),
        ("2", "Layout", "PrepareUiCanvas\nFrame", C["accent2"]),
        ("3", "Paint", "PaintUiCanvases", C["accent3"]),
        ("4", "Params", "screen rects\n+ texts", C["accent4"]),
        ("5", "GPU", "UI pass after\nscene", C["accent"]),
    ], y=1.55, h=3.4)
    caption(s, "ImGui (if enabled): NewFrame/Render in OnRender via IImGuiLayer — tools only, not product UI.")

    s = content("GUI — key types")
    for i, (t, sub, acc) in enumerate([
        ("IUiElement", "retained node API", C["accent"]),
        ("UiCanvasComponent", "ECS canvas root", C["accent2"]),
        ("IUiControlsFactory", "create widgets", C["accent3"]),
        ("UiInputRouter", "hit-test / focus", C["accent4"]),
        ("UiTheme / Catalog", "semantic colors", C["accent"]),
        ("UiToolkitSettings", "Native vs ImGui", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.45 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=18, sub_size=15)

    # --- 2D Sprites ---
    s = content("2D sprites — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "Textured quads for characters, props, HUD world sprites, VFX overlays",
        "SpriteComponent → SceneSpriteDraw with sort modes & 2D lighting modes",
        "Flipbook animation via SpriteAnimatorComponent + optional 2D anim FSM",
        "Parametric FX: outline, hit flash, dissolve (sprite.frag modes 13–15)",
        "Works with tilemaps, parallax, Camera2D rigs, and composite / minimap capture",
    ], size=19, gap=16)

    s = content("2D sprites — data flow")
    for i, (title, sub, acc) in enumerate([
        ("SpriteComponent", "atlas · UV · tint", C["accent"]),
        ("Animator / FSM", "flipbook · events", C["accent2"]),
        ("Scene collect", "→ SceneSpriteDraw", C["accent3"]),
        ("Params.sprites", "sort · light mode", C["accent4"]),
        ("sprite.frag", "lit / FX modes", C["accent"]),
    ]):
        x = 0.5 + i * 2.55
        box(s, Inches(x), Inches(2.2), Inches(2.35), Inches(2.4), title, sub, fill=C["panel2"], accent=acc, title_size=14, sub_size=13)
        if i < 4:
            h_arrow(s, Inches(x + 2.35), Inches(3.25), Inches(0.2))
    caption(s, "World sprites also appear as SceneSpriteDraw after opaque 3D — shared present path.")

    s = content("2D sprites — companion systems")
    for i, (t, lines, acc) in enumerate([
        ("Camera & parallax", ["Camera2DComponent", "Camera2DRig / shake", "ParallaxLayerComponent"], C["accent"]),
        ("Tilemaps", ["TilemapComponent", "TMX import", "Gameplay grid / spawn"], C["accent2"]),
        ("Motion & nav", ["CharacterController2D", "GridNavAgent2D", "One-way platforms"], C["accent3"]),
        ("Events & FX", ["Anim hitboxes", "Sprite event → VFX", "SpriteFx2D modes"], C["accent4"]),
    ]):
        x = 0.55 + i * 3.2
        lane(s, Inches(x), Inches(1.35), Inches(3.05), Inches(4.85), t, accent=acc)
        for j, line in enumerate(lines):
            box(s, Inches(x + 0.2), Inches(2.1 + j * 1.15), Inches(2.65), Inches(0.95), line, fill=C["panel2"], title_size=15)

    # --- 3D Animation ---
    s = content("3D animation — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "SkinnedMeshComponent draws GPU-skinned meshes with joint palettes",
        "AnimatorComponent: clip playback, loop modes, crossfade, palette compute",
        "Character3DAnimFsmComponent: locomotion blend + combat overlays (M2)",
        "Roadmap M1–M4 complete (API, FSM, blend, events); M5–M6 scale/tooling",
        "Optional skinned LOD via paletteUpdateStride during lit collect",
    ], size=19, gap=16)

    s = content("3D animation — pipeline")
    anim_flow = [
        ("Skeleton\n+ clips", C["accent"]),
        ("Animator\nComponent", C["accent2"]),
        ("Anim FSM\n(optional)", C["accent3"]),
        ("Joint\npalette", C["accent4"]),
        ("Skinned\nSceneDraw", C["accent"]),
        ("scene.vert\nskinning", C["accent2"]),
    ]
    for i, (t, acc) in enumerate(anim_flow):
        x = 0.55 + i * 2.15
        a, b = t.split("\n")
        box(s, Inches(x), Inches(2.4), Inches(1.95), Inches(1.9), a, b, fill=C["panel2"], accent=acc, title_size=15, sub_size=13)
        if i < 5:
            h_arrow(s, Inches(x + 1.95), Inches(3.2), Inches(0.2))
    caption(s, "Priorities: Anim FSM (~100) drives Animator (~200) so overlays win cleanly.")

    s = content("3D animation — key types")
    for i, (t, sub, acc) in enumerate([
        ("Skeleton", "joints · bind pose · clips", C["accent"]),
        ("AnimatorComponent", "play · crossfade · palette", C["accent2"]),
        ("SkinnedMeshComponent", "GPU skin · materials", C["accent3"]),
        ("Character3DAnimFsm", "loco blend · combat", C["accent4"]),
        ("Root motion APIs", "extract · apply · arbitrate", C["accent"]),
        ("CharacterCameraRig", "3rd-person follow", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.45 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=18, sub_size=15)

    # --- VFX ---
    s = content("Particles & VFX — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "ParticleEmitterComponent owns CPU particle slots (rate, cone, gravity, fade)",
        "VfxPlayerComponent façade: Play / PlayOnce / Stop over emitters & prefabs",
        "VfxAsset (.afirevfx) + VfxLibrary builtins (explosion, fire, smoke…)",
        "Collected as SceneParticleInstance — additive billboard pass in present",
        "Sprite animation events can spawn one-shot VFX without custom glue",
    ], size=19, gap=16)

    s = content("VFX — architecture diagram")
    box(s, Inches(0.7), Inches(1.4), Inches(3.5), Inches(1.5), "VfxLibrary", "builtin presets", fill=C["panel2"], accent=C["accent2"], title_size=18, sub_size=14)
    box(s, Inches(4.9), Inches(1.4), Inches(3.5), Inches(1.5), "VfxAsset", ".afirevfx file", fill=C["panel2"], accent=C["accent3"], title_size=18, sub_size=14)
    box(s, Inches(9.1), Inches(1.4), Inches(3.5), Inches(1.5), "Author / Agent", "JSON bake path", fill=C["panel2"], accent=C["accent4"], title_size=18, sub_size=14)
    v_arrow(s, Inches(6.5), Inches(3.0), Inches(0.4))
    box(s, Inches(3.5), Inches(3.5), Inches(6.3), Inches(1.2), "VfxPlayerComponent", "Play · modules · tick", fill=C["panel3"], accent=C["accent"], title_size=18, sub_size=14)
    v_arrow(s, Inches(6.5), Inches(4.75), Inches(0.35))
    box(s, Inches(1.5), Inches(5.2), Inches(4.5), Inches(1.05), "ParticleEmitterComponent", fill=C["panel2"], accent=C["accent2"], title_size=16)
    box(s, Inches(7.3), Inches(5.2), Inches(4.5), Inches(1.05), "Params.particles → GPU", fill=C["panel2"], accent=C["accent3"], title_size=16)

    s = content("VFX — runtime tick")
    process_row(s, [
        ("1", "Play", "VfxPlayer\nPlayOnce", C["accent"]),
        ("2", "Modules", "apply bust\nrates / color", C["accent2"]),
        ("3", "Simulate", "CPU emitter\nslots", C["accent3"]),
        ("4", "Collect", "Scene particle\ninstances", C["accent4"]),
        ("5", "Present", "additive\nbillboards", C["accent"]),
    ], y=1.55, h=3.4)
    caption(s, "ParticleEmitterComponent remains the only owner of particle slots.")

    # --- AI ---
    s = content("Game AI — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "Optional subsystem — call SimulateGameAi from your OnUpdate when needed",
        "AiAgentComponent hosts blackboard + selected behaviors on one entity",
        "Built-ins: FSM, GOAP, fuzzy logic, steering, grid pathfinding",
        "2D grid nav integrates with tilemap gameplay (chase / patrol / click-to-move)",
        "Separate from asset-authoring Agent (LLM) — gameplay AI never requires Studio",
    ], size=19, gap=16)

    s = content("Game AI — composition")
    box(s, Inches(4.7), Inches(1.4), Inches(3.9), Inches(1.35), "AiAgentComponent", "blackboard · brain", fill=C["panel3"], accent=C["accent"], title_size=18, sub_size=14)
    behaviors = [
        (0.7, 3.2, "FSM", C["accent"]),
        (3.3, 3.2, "GOAP", C["accent2"]),
        (5.9, 3.2, "Fuzzy", C["accent3"]),
        (8.5, 3.2, "Steering", C["accent4"]),
        (11.1, 3.2, "Path", C["accent"]),
    ]
    # fix last box overflow - use 5 equal
    for i, (t, acc) in enumerate([
        ("FSM", C["accent"]),
        ("GOAP", C["accent2"]),
        ("Fuzzy", C["accent3"]),
        ("Steering", C["accent4"]),
        ("Grid path", C["accent"]),
    ]):
        x = 0.7 + i * 2.5
        box(s, Inches(x), Inches(3.3), Inches(2.3), Inches(1.2), t, fill=C["panel2"], accent=acc, title_size=16)
    v_arrow(s, Inches(6.5), Inches(2.8), Inches(0.45))
    box(s, Inches(2.5), Inches(5.0), Inches(8.3), Inches(1.15), "SimulateGameAi(world, timing, context)", fill=C["panel3"], accent=C["accent2"], title_size=17)
    for x in (1.7, 4.2, 6.7, 9.2, 11.7):
        pass  # visual only via caption
    caption(s, "Behaviors live under afire/ai/{fsm,goap,fuzzy,steering,path}/")

    s = content("Game AI — tick placement")
    lane(s, Inches(0.65), Inches(1.35), Inches(12.0), Inches(4.9), "Typical OnUpdate order (game-owned)", accent=C["accent"])
    for i, t in enumerate(["Player input", "Physics step", "SimulateGameAi", "Anim / motors", "Cleanup / destroy"]):
        box(s, Inches(1.0 + i * 2.35), Inches(2.3), Inches(2.2), Inches(2.8), f"{i+1}", t, fill=C["panel2"], accent=C["accent2"] if i != 2 else C["accent"], title_size=22, sub_size=15)
        if i < 4:
            h_arrow(s, Inches(3.15 + i * 2.35), Inches(3.55), Inches(0.2))

    # ═══ 05 Physics (expanded) ═══
    section("05", "Physics — 2D & 3D", "Bake · joints · layers · character motors")

    s = content("Physics — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "PhysicsSubsystem façade: worlds, queries, characters, triggers (afire/physics/)",
        "Call Simulate2D / SimulateAll3D from OnUpdate after intent, before render sampling",
        "Colliders are OOP: Collider2D/3D + Dynamic* · baked via ColliderBakePipeline*",
        "2D: broad-phase bake → integrate → contacts → joints; 3D: sphere/capsule vs statics",
        "Same 16-bit category/mask filter model on both dimensions (CollisionFilter2D/3D)",
    ], size=19, gap=14)

    s = content("Physics — 2D pipeline")
    process_row(s, [
        ("1", "Bake", "statics · tilemap", C["accent"]),
        ("2", "Integrate", "Rigidbody2D", C["accent2"]),
        ("3", "Contacts", "static · dynamic", C["accent3"]),
        ("4", "Joints", "JointSolver2D", C["accent4"]),
        ("5", "Queries", "ray · overlap · arc", C["accent"]),
    ], y=1.5, h=3.3)
    caption(s, "TilemapCollider2DComponent bakes TileDefinition shapes; SetBroadPhaseCellSize2D keeps queries in sync.")

    s = content("Physics — 3D pipeline")
    process_row(s, [
        ("1", "Statics", "ContributesStatic…", C["accent"]),
        ("2", "Dynamics", "sphere / capsule", C["accent2"]),
        ("3", "Characters", "kinematic motor", C["accent3"]),
        ("4", "Triggers", "enter / exit", C["accent4"]),
        ("5", "Joints", "DistanceJoint3D", C["accent"]),
    ], y=1.5, h=3.3)
    caption(s, "SimulateAll3D: rigidbodies → CharacterControllerWorld3D → TriggerVolumeWorld3D. CCD via SweptCcd3D.")

    s = content("Layers, filters & character controllers")
    lane(s, Inches(0.65), Inches(1.3), Inches(5.9), Inches(5.2), "Layers / filters", accent=C["accent"])
    lane(s, Inches(6.8), Inches(1.3), Inches(5.85), Inches(5.2), "Character motors", accent=C["accent3"])
    for i, t in enumerate(["16-bit category + mask", "Env · Player · Enemy · Proj · Trigger", "ShouldCollide both ways", "Queries & triggers honor masks"]):
        box(s, Inches(1.0), Inches(1.95 + i * 1.0), Inches(5.2), Inches(0.8), t, fill=C["panel2"], accent=C["accent2"], title_size=15)
    for i, t in enumerate(["CC2D: coyote · jump buffer · one-way", "CC3D: slide · step · kinematic", "Excluded from dynamic sphere solver", "Simulate* before relying on pose"]):
        box(s, Inches(7.15), Inches(1.95 + i * 1.0), Inches(5.15), Inches(0.8), t, fill=C["panel2"], accent=C["accent3"], title_size=15)

    s = content("Physics — key types")
    for i, (t, sub, acc) in enumerate([
        ("PhysicsSubsystem", "facade · 2D/3D worlds", C["accent"]),
        ("PhysicsWorld2D/3D", "simulate · contacts", C["accent2"]),
        ("PhysicsQueryWorld*", "overlap · raycast", C["accent3"]),
        ("ColliderBakePipeline*", "static shape bake", C["accent4"]),
        ("DistanceJoint* / materials", "constraints · restitution", C["accent"]),
        ("PhysicsBodyHandoff3D", "carry / throw attach", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=16, sub_size=14)

    # ═══ 06 World presentation ═══
    section("06", "World presentation", "Terrain · foliage · water · sky — environment stack")

    s = content("Environment stack — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "Outdoor scenes stack terrain + sky/IBL + water + foliage under one SubmitLit",
        "Roadmaps: WATER_ROADMAP, FOLIAGE_ROADMAP, OPEN_WORLD_ACTION — ship in parallel with AI-native",
        "TimeOfDayDriver + FogVolume / PostProcessVolume drive lighting & atmosphere params",
        "Demos: Terrain #4 · Sky #2 · WaterLake #23 · FoliageWind #27 · GrassField #28 · TOD #17",
        "Collect stays on SceneRenderParams — no special game-side Vulkan for environment",
    ], size=19, gap=14)

    s = content("Terrain & sky")
    lane(s, Inches(0.65), Inches(1.3), Inches(5.9), Inches(5.2), "Terrain", accent=C["accent"])
    lane(s, Inches(6.8), Inches(1.3), Inches(5.85), Inches(5.2), "Sky / atmosphere", accent=C["accent2"])
    for i, t in enumerate(["TerrainComponent heightfield", "TerrainMeshGenerator settings", "Brush · TryRaycastWorld", "CSM receive · ground materials"]):
        box(s, Inches(1.0), Inches(1.95 + i * 1.0), Inches(5.2), Inches(0.8), t, fill=C["panel2"], accent=C["accent"], title_size=15)
    for i, t in enumerate(["SkyComponent box/dome/plane", "HDR equirect IBL layers", "worldClearColor fallback", "TOD · fog · post volumes"]):
        box(s, Inches(7.15), Inches(1.95 + i * 1.0), Inches(5.15), Inches(0.8), t, fill=C["panel2"], accent=C["accent2"], title_size=15)

    s = content("Water architecture")
    process_row(s, [
        ("1", "Opaque", "snapshot color/depth", C["accent"]),
        ("2", "WaterBody", "waterDraws list", C["accent2"]),
        ("3", "Gerstner", "displace · foam", C["accent3"]),
        ("4", "SSR / IBL", "refract binding 13", C["accent4"]),
        ("5", "Shadows", "receive CSM only", C["accent"]),
    ], y=1.5, h=3.3)
    caption(s, "VulkanWaterPass after opaque snapshot; depth test off; discard above scene. Never casts shadows.")

    s = content("Foliage & instancing")
    for i, (t, sub, acc) in enumerate([
        ("GrassField", "streamed chunks · terrain mask", C["accent"]),
        ("Foliage pass", "GPU instances · SSBO bind 15", C["accent2"]),
        ("Wind field", "WindSettings · shared with water", C["accent3"]),
        ("Rigid instancing", "props/crowds · bind 16", C["accent4"]),
        ("MeshLod", "submit resolve · skin stride", C["accent"]),
        ("Billboards", "impostor precursor facing", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=18, sub_size=14)

    s = content("Environment — frame collect")
    box(s, Inches(4.9), Inches(1.35), Inches(3.5), Inches(1.15), "TimeOfDay / volumes", "sun · fog · post", fill=C["panel3"], accent=C["accent"], title_size=16, sub_size=13)
    v_arrow(s, Inches(6.5), Inches(2.5), Inches(0.3))
    for i, t in enumerate(["Terrain", "Sky / clear", "WaterBody", "Foliage / LOD"]):
        box(s, Inches(0.7 + i * 3.15), Inches(3.0), Inches(3.0), Inches(1.2), t, fill=C["panel2"], accent=C["accent2"], title_size=16)
    v_arrow(s, Inches(6.5), Inches(4.25), Inches(0.3))
    box(s, Inches(3.2), Inches(4.7), Inches(6.9), Inches(1.15), "SubmitLit → SceneRenderParams → HDR graph", fill=C["panel3"], accent=C["accent3"], title_size=16)

    # ═══ 07 Audio ═══
    section("07", "Audio", "Buses · spatial · load vs tick")

    s = content("Audio — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "SoundSubsystem → SoundEngine → SoundMixer → ISoundOutput (platform)",
        "Main-thread mix: ProcessAudioListeners → ambient → ProcessSoundCues → PumpFrame",
        "Clips: WAV decode via WavDecoder / SoundFileLoader; procedural presets for demos",
        "BGM via IEngineContext::TrySetBackgroundMusic — set before heavy OnAttach work",
        "ECS: SoundCueComponent queues; AudioListenerComponent picks active pose by priority",
    ], size=19, gap=14)

    s = content("Audio — runtime pipeline")
    process_row(s, [
        ("1", "Load", "WAV → SoundClip", C["accent"]),
        ("2", "Listener", "priority pose", C["accent2"]),
        ("3", "Cues", "Queue / QueueAtWorld", C["accent3"]),
        ("4", "Mixer", "bus · attenuate · pan", C["accent4"]),
        ("5", "Pump", "SoundEngine frame", C["accent"]),
    ], y=1.5, h=3.3)
    caption(s, "spatialBlend=0 → full 2D/UI one-shots; QueueAtWorld defaults blend=1 with min/max distance.")

    s = content("Spatial audio & buses")
    for i, (t, sub, acc) in enumerate([
        ("AudioListener", "highest priority wins; else main camera", C["accent"]),
        ("Distance atten.", "minDistance → maxDistance falloff", C["accent2"]),
        ("Stereo pan", "from listener right vector", C["accent3"]),
        ("Ambient zones", "ProcessAmbientZones → mixer", C["accent4"]),
        ("BGM bus", "looping bed via engine context", C["accent"]),
        ("Voice mux", "multiple cues on one SoundCue", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=17, sub_size=14)

    s = content("Asset load vs tick")
    lane(s, Inches(0.65), Inches(1.3), Inches(5.9), Inches(5.2), "Load / register", accent=C["accent"])
    lane(s, Inches(6.8), Inches(1.3), Inches(5.85), Inches(5.2), "Per-frame tick", accent=C["accent3"])
    for i, t in enumerate(["RegisterSound / file decode", "ProceduralSoundPresets", "Hold SoundClip SharedPtr", "BGM set once (or rare)"]):
        box(s, Inches(1.0), Inches(1.95 + i * 1.0), Inches(5.2), Inches(0.8), t, fill=C["panel2"], accent=C["accent2"], title_size=15)
    for i, t in enumerate(["ProcessAudioListeners", "ProcessSoundCues(world)", "Mixer apply spatial", "SoundEngine::PumpFrame"]):
        box(s, Inches(7.15), Inches(1.95 + i * 1.0), Inches(5.15), Inches(0.8), t, fill=C["panel2"], accent=C["accent3"], title_size=15)

    # ═══ 08 Asset pipeline (non-AI) ═══
    section("08", "Asset pipeline", "glTF · WorldAssets · catalogs · hot reload — no LLM required")

    s = content("Asset pipeline — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "world.Assets() (WorldAssets): register, sync load, async RequestLoad + main-thread Pump",
        "Keys are logical strings under AFIRE_BUILD_ASSETS_DIR — not always absolute paths",
        "glTF: RequestGltf / LoadSkinnedGltf · GltfSceneImporter · prefab overrides (v2)",
        "Catalogs: project asset scan (Editor) · GeneratedAssetPaths (C#) · demo registrars",
        "Hot reload: TilemapMapSourceComponent · scene reload · RegionAssetStreamer for open world",
    ], size=19, gap=14)

    s = content("WorldAssets — data flow")
    process_row(s, [
        ("1", "Register", "mesh · tex · sound", C["accent"]),
        ("2", "Request", "async job queue", C["accent2"]),
        ("3", "Pump", "main thread", C["accent3"]),
        ("4", "Ready", "IsGltfReady…", C["accent4"]),
        ("5", "Bind", "ECS components", C["accent"]),
    ], y=1.5, h=3.3)
    caption(s, "AssetHandle RAII pins cache entries. CancelLoad while Queued. RegionAssetStreamer reuses the same cache.")

    s = content("glTF import paths")
    for i, (t, sub, acc) in enumerate([
        ("GltfDataLoader", "parse buffers · materials", C["accent"]),
        ("GltfSceneImporter", "nodes → GameObjects", C["accent2"]),
        ("GltfPrefabImporter", "Agent / editor bake path", C["accent3"]),
        ("SkinnedGltfAsset", "skeleton · clips · mesh", C["accent4"]),
        ("MultiMaterial", "submesh material slots", C["accent"]),
        ("Instance overrides", "persist mesh/mat edits", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=17, sub_size=14)

    s = content("Catalogs, streaming & hot reload")
    for i, (t, body, acc) in enumerate([
        ("Project catalog", "Editor scans assets/ · project.afire roots", C["accent"]),
        ("Region streaming", "LoadRegion / Unload · Pump until ready", C["accent2"]),
        ("Hot reload", "TMX / map source · scene reopen · PIE reload", C["accent3"]),
        ("Procedural fallback", "checkerboard · unit cube · sound presets", C["accent4"]),
    ]):
        band(s, 1.35 + i * 1.25, t, body, acc)

    # ═══ 09 AfireEditor ═══
    section("09", "AfireEditor", "Engine-hosted editor · undo commands · shared with Studio")

    s = content("AfireEditor — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "Godot-style 2D/3D editor as separate exe linking AfireEngine (AFIRE_BUILD_AFIRE_EDITOR)",
        "Services live under afire/editor/ — EditorGame is an IGame, same loop as demos",
        "Dock shell on retained UI (AfireDockWorkspace); optional ImGui file menu",
        "Shared scene services with Studio: selection, commands, serialize — Agent is optional add-on",
        "Prototype lineage: SceneEditor3DDemo (#10) → EditorViewport / pick / gizmo",
    ], size=19, gap=14)

    s = content("Editor — layered services")
    for i, (t, sub, acc) in enumerate([
        ("EditorApplication", "edit mode · dock shell · fly cam", C["accent"]),
        ("EditorProject", "project.afire · asset roots", C["accent2"]),
        ("EditorSelection", "primary set · panel callbacks", C["accent3"]),
        ("EditorCommandStack", "undo / redo mutations", C["accent4"]),
        ("EditorViewport", "scissor · gizmos · pick", C["accent"]),
        ("SceneSerializer", "afire_scene_v4 · 28+ handlers", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=17, sub_size=14)

    s = content("Undo commands — pattern")
    process_row(s, [
        ("1", "Intent", "UI / gizmo / menu", C["accent"]),
        ("2", "Command", "IEditorCommand", C["accent2"]),
        ("3", "Do", "mutate world", C["accent3"]),
        ("4", "Stack", "push for undo", C["accent4"]),
        ("5", "Undo", "inverse apply", C["accent"]),
    ], y=1.5, h=3.3)
    caption(s, "Stack covers transform, create/delete/duplicate, material/mesh/light edits. PIE reloads editor scene snapshot.")

    s = content("Shared with Studio (no Agent focus)")
    for i, (t, sub, acc) in enumerate([
        ("Same Engine", "SubmitLit · ECS · Vulkan present", C["accent"]),
        ("Scene files", "v4 serializer both hosts", C["accent2"]),
        ("Commands", "undoable mutations API", C["accent3"]),
        ("Selection model", "hierarchy ↔ inspector", C["accent4"]),
        ("project.afire", "name · main scene · roots", C["accent"]),
        ("Agent optional", "same AfireAgent if enabled", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=17, sub_size=14)

    # ═══ 10 Build / tooling / demos ═══
    section("10", "Build, tooling & demos", "CMake targets · DemoCatalog · teaching surface")

    s = content("Build & tooling — role")
    bullets(s, Inches(0.9), Inches(1.4), Inches(11.5), Inches(5.0), [
        "Root CMake: AfireEngine library · AfireDemo shell · optional AfireEditor · tests",
        "Flags: AFIRE_BUILD_TESTS · AFIRE_ENABLE_IMGUI · AFIRE_ENABLE_AGENT · AFIRE_BUILD_AFIRE_EDITOR",
        "Presets (debug / release / editor-debug); AFIRE_ENGINE_ROOT for sibling sharp/template",
        "Assets copied to AFIRE_BUILD_ASSETS_DIR; shaders → SPIR-V at build time",
        "AfireDemo DemoCatalog = interactive syllabus — 33 modes, hotkeys, programming-guide links",
    ], size=19, gap=14)

    s = content("CMake target map")
    for i, (t, sub, acc) in enumerate([
        ("AfireEngine", "runtime lib · public headers", C["accent"]),
        ("AfireDemo", "shell + DemoCatalog", C["accent2"]),
        ("AfireEditor", "optional editor exe", C["accent3"]),
        ("Afire*Tests", "gtest · physics/agent/…", C["accent4"]),
        ("game_template", "out-of-tree link sample", C["accent"]),
        ("afire-sharp host", "ScriptHost + bindings", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=18, sub_size=14)

    s = content("DemoCatalog — teaching surface")
    for i, (t, sub, acc) in enumerate([
        ("Launcher", "TAB · digits · letter hotkeys", C["accent"]),
        ("Graphics path", "#1–4 · #15–17 · #21–23 · #27–28", C["accent2"]),
        ("2D gameplay", "#6 · #19 · #26 F · platformer", C["accent3"]),
        ("3D gameplay", "#5 · #8–9 · #29 P · #32 U", C["accent4"]),
        ("Tools", "#10 editor · #20 ImGui · #24", C["accent"]),
        ("AI / Forge", "#14 steering · #33 Forge", C["accent2"]),
    ]):
        col, row = i % 3, i // 3
        box(s, Inches(0.7 + col * 4.15), Inches(1.4 + row * 2.4), Inches(3.95), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=17, sub_size=14)

    s = content("Developer workflow loop")
    process_row(s, [
        ("1", "cmake", "configure preset", C["accent"]),
        ("2", "build", "Engine · Demo", C["accent2"]),
        ("3", "run", "AfireDemo mode", C["accent3"]),
        ("4", "guide", "programming-guide", C["accent4"]),
        ("5", "tests", "gtest filters", C["accent"]),
    ], y=1.5, h=3.3)
    caption(s, "Shell shortcuts: H help · F3 FPS · F9 video · F12 screenshot · TAB launcher. Docs site via docs/site/build-docs.py.")

    # ═══ 11 C# / Studio ═══
    section("11", "C# & Studio", "Managed games and the Avalonia editor")

    s = content("C# call stack")
    for i, (t, sub, acc) in enumerate([
        ("Your game DLL", "Afire.Scripting bootstrap", C["accent"]),
        ("AfireScriptHost", "CoreCLR host", C["accent2"]),
        ("Afire.Bindings", "generated mirrors", C["accent3"]),
        ("AfireInterop", "native ABI", C["accent4"]),
        ("AfireEngine", "same ECS & Vulkan", C["accent"]),
    ]):
        y = 1.3 + i * 1.0
        box(s, Inches(2.3), Inches(y), Inches(8.7), Inches(0.85), f"{t}  —  {sub}", fill=C["panel2"], accent=acc, title_size=17)
        if i < 4:
            v_arrow(s, Inches(6.5), Inches(y + 0.85), Inches(0.15))

    s = content("Two languages, one loop")
    lane(s, Inches(0.65), Inches(1.3), Inches(5.9), Inches(5.2), "C++", accent=C["accent"])
    lane(s, Inches(6.8), Inches(1.3), Inches(5.85), Inches(5.2), "C#", accent=C["accent3"])
    for i, t in enumerate(["Implement IGame", "Link AfireEngine", "OnUpdate simulate", "SubmitLit in OnRender"]):
        box(s, Inches(1.0), Inches(1.95 + i * 1.0), Inches(5.2), Inches(0.8), t, fill=C["panel2"], accent=C["accent2"], title_size=16)
    for i, t in enumerate(["Game class in DLL", "ScriptHost loads it", "Bindings → interop", "Same SubmitLit* APIs"]):
        box(s, Inches(7.15), Inches(1.95 + i * 1.0), Inches(5.15), Inches(0.8), t, fill=C["panel2"], accent=C["accent3"], title_size=16)

    s = content("Afire Studio — layers")
    for i, (t, sub, acc) in enumerate([
        ("Views", "Avalonia + SastrugiUI docking", C["accent"]),
        ("ViewModels", "UI state · raise commands", C["accent2"]),
        ("Application", "LightMediator handlers", C["accent3"]),
        ("Engine session", "IAfireEngineSession", C["accent4"]),
        ("NativeHost + Engine", "afirestudio_host_* · run_frame", C["accent"]),
    ]):
        y = 1.3 + i * 1.0
        box(s, Inches(1.2), Inches(y), Inches(10.9), Inches(0.85), f"{t}  —  {sub}", fill=C["panel2"], accent=acc, title_size=17)
        if i < 4:
            v_arrow(s, Inches(6.5), Inches(y + 0.85), Inches(0.15))

    # ═══ 06 AI-native infrastructure ═══
    section("12", "AI-native infrastructure", "Optional authoring · deterministic bake · runtime stays offline")

    s = content("AI-native — product intent")
    for i, (t, body, acc) in enumerate([
        ("Prompt in", "Studio / Editor: natural language + modality", C["accent"]),
        ("Propose", "LLM emits ForgeLang or schema JSON — not final bytes", C["accent2"]),
        ("Bake", "Engine pipelines write real assets under assets/", C["accent3"]),
        ("Ship offline", "Play uses WorldAssets only — no LLM in the frame loop", C["accent4"]),
    ]):
        band(s, 1.35 + i * 1.25, t, body, acc)
    caption(s, "Code-first always works: C++ / C# games never require Agent, Studio, or llama.cpp.")

    s = content("AI-native — system context")
    box(s, Inches(4.9), Inches(2.85), Inches(3.5), Inches(1.45), "AfireAgent", "jobs · validate · route bake", fill=C["panel3"], accent=C["accent"], title_size=18, sub_size=13)
    box(s, Inches(0.55), Inches(1.35), Inches(3.5), Inches(1.25), "Afire Studio", "prompt UX · Accept/Reject", fill=C["panel2"], accent=C["accent2"], title_size=16, sub_size=13)
    box(s, Inches(0.55), Inches(4.55), Inches(3.5), Inches(1.25), "AfireEditor (C++)", "same Agent API", fill=C["panel2"], accent=C["accent2"], title_size=16, sub_size=13)
    box(s, Inches(9.25), Inches(1.35), Inches(3.5), Inches(1.25), "LLM providers", "local :9931 · cloud · CI", fill=C["panel2"], accent=C["accent3"], title_size=16, sub_size=13)
    box(s, Inches(9.25), Inches(2.9), Inches(3.5), Inches(1.25), "Bake pipelines", "MeshForge · JsonParam", fill=C["panel2"], accent=C["accent4"], title_size=16, sub_size=13)
    box(s, Inches(9.25), Inches(4.55), Inches(3.5), Inches(1.25), "assets/generated", "+ *.afiregen.json", fill=C["panel2"], accent=C["accent"], title_size=16, sub_size=13)
    box(s, Inches(4.9), Inches(5.0), Inches(3.5), Inches(1.0), "AfireEngine play", "loads like hand art", fill=C["panel2"], accent=C["accent3"], title_size=15, sub_size=12)
    h_arrow(s, Inches(4.1), Inches(1.85), Inches(0.7))
    h_arrow(s, Inches(8.45), Inches(3.4), Inches(0.7))
    v_arrow(s, Inches(6.5), Inches(4.3), Inches(0.6))
    caption(s, "NativeHost ABI for Studio only — never game AfireInterop. afire-sharp consumes assets, does not own Agent.")

    s = content("Layer ownership")
    for i, (t, sub, acc) in enumerate([
        ("AfireAgent", "Queue · modality · repair · provenance", C["accent"]),
        ("IAgentLlmProvider", "LocalLlamaCpp · HttpCloud · Passthrough", C["accent2"]),
        ("IAssetBakePipeline", "MeshBake · JsonParam · future plugins", C["accent3"]),
        ("Import / catalog", "glTF · SceneSerializer · WorldAssets", C["accent4"]),
        ("Studio / Editor UI", "Submit · poll · Accept/Reject · docks", C["accent"]),
    ]):
        y = 1.25 + i * 1.0
        box(s, Inches(0.9), Inches(y), Inches(11.5), Inches(0.85), f"{t}  —  {sub}", fill=C["panel2"], accent=acc, title_size=17)

    s = content("LLM providers — Strategy + Factory")
    for i, (t, lines, acc) in enumerate([
        ("LocalLlamaCpp", ["DEFAULT", "localhost:9931", "/v1/chat/completions", "weights out-of-process"], C["accent3"]),
        ("HttpCloud", ["AFIRE_AGENT_LLM=cloud", "endpoint + API key", "model id via env", "never commit secrets"], C["accent2"]),
        ("Passthrough", ["CI / offline tests", "fixture completions", "deterministic", "no live server"], C["accent4"]),
    ]):
        x = 0.7 + i * 4.15
        lane(s, Inches(x), Inches(1.35), Inches(3.95), Inches(4.85), t.upper(), accent=acc)
        for j, line in enumerate(lines):
            box(s, Inches(x + 0.25), Inches(2.0 + j * 0.95), Inches(3.45), Inches(0.8), line, fill=C["panel2"], title_size=16)
    caption(s, "LlmProviderFactory + ForgeLlmPromptAdapter reuse the same providers for Forge mesh prompts.")

    s = content("Authoring pipeline — end to end")
    process_row(s, [
        ("1", "Prompt", "text + modality", C["accent"]),
        ("2", "Enqueue", "AgentJob", C["accent2"]),
        ("3", "LLM", "Forge / JSON", C["accent3"]),
        ("4", "Validate", "schema · repair", C["accent4"]),
        ("5", "Bake", "deterministic", C["accent"]),
        ("6", "Accept", "keep on disk", C["accent2"]),
    ], y=1.45, h=3.35)
    caption(s, "Reject / cancel purges scratch. Runtime never calls the LLM.")

    s = content("Authoring pipeline — sequence")
    for i, (t, sub, acc) in enumerate([
        ("Studio / Editor", "agent_submit via NativeHost or C++ API", C["accent"]),
        ("AfireAgent", "Pump queue · pick provider · system card", C["accent2"]),
        ("Validate + repair", "fail-fast before expensive CSG / bake", C["accent3"]),
        ("Bake + provenance", "files + *.afiregen.json under generated/", C["accent4"]),
        ("Preview → Accept", "catalog refresh · WorldAssets register", C["accent"]),
    ]):
        x = 0.5 + i * 2.55
        box(s, Inches(x), Inches(2.0), Inches(2.4), Inches(3.0), t, sub, fill=C["panel2"], accent=acc, title_size=15, sub_size=13)
        if i < 4:
            h_arrow(s, Inches(x + 2.4), Inches(3.35), Inches(0.15))
    caption(s, "Bake off main thread when possible; main-thread Pump only for asset register / UI progress.")

    s = content("Bake pipelines")
    lane(s, Inches(0.65), Inches(1.3), Inches(5.9), Inches(5.2), "MeshBakePipeline", accent=C["accent"])
    lane(s, Inches(6.8), Inches(1.3), Inches(5.85), Inches(5.2), "JsonParamBakePipeline", accent=C["accent3"])
    for i, t in enumerate(["AgentJob(Mesh)", "LLM → ForgeLang", "ForgeCompileToGlb", "Import · prefab path"]):
        box(s, Inches(1.0), Inches(1.95 + i * 1.0), Inches(5.2), Inches(0.8), t, fill=C["panel2"], accent=C["accent2"], title_size=16)
    for i, t in enumerate(["Texture · Material · VFX", "Audio · World · Env volume", "Scene · Tilemap · Prefab", "Sprites · Animation clips"]):
        box(s, Inches(7.15), Inches(1.95 + i * 1.0), Inches(5.15), Inches(0.8), t, fill=C["panel2"], accent=C["accent3"], title_size=16)

    s = content("Generation modalities")
    for i, (t, sub, acc) in enumerate([
        ("Core art", "Mesh · texture · material · VFX · sprites · anim", C["accent"]),
        ("World", "Scene ops · tilemaps · prefabs · LOD / variants", C["accent2"]),
        ("Audio / env", "SFX loops · terrain/foliage/water/sky params", C["accent3"]),
        ("Later tracks", "Shader graphs · dialogue · navmesh · multiplayer", C["accent4"]),
    ]):
        col, row = i % 2, i // 2
        box(s, Inches(0.7 + col * 6.3), Inches(1.4 + row * 2.4), Inches(6.0), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=24, sub_size=16)

    s = content("On-disk layout & provenance")
    box(s, Inches(0.7), Inches(1.4), Inches(7.5), Inches(4.6),
        "assets/generated/<modality>/<jobId>/",
        "preview + final bytes\n*.afiregen.json  — seed, provider, prompt hash, stage timings\nAccept keeps · Reject / cancel purges scratch\nSame keys as hand-authored content for WorldAssets",
        fill=C["panel2"], accent=C["accent"], title_size=20, sub_size=15)
    for i, (t, sub) in enumerate([
        ("AFIRE_ENABLE_AGENT", "feature flag"),
        ("AFIRE_AGENT_LLM", "local | cloud"),
        ("Metering", "cancel · cache"),
        ("Image-gen", "optional adapter"),
    ]):
        box(s, Inches(8.5), Inches(1.4 + i * 1.15), Inches(4.15), Inches(1.0), t, sub, fill=C["panel2"], accent=C["accent2"], title_size=15, sub_size=13)

    s = content("Studio host & dual clients")
    process_row(s, [
        ("1", "UI", "docked Agent pane", C["accent"]),
        ("2", "Host", "afirestudio_host_*", C["accent2"]),
        ("3", "Agent", "shared C++ API", C["accent3"]),
        ("4", "Disk", "generated assets", C["accent4"]),
        ("5", "Play", "engine load", C["accent"]),
    ], y=1.5, h=3.2)
    caption(s, "SastrugiUI docking is library-first. Editor panel and Studio share AfireAgent — games stay on runtime asset APIs.")

    s = content("Performance & safety rules")
    for i, (t, body, acc) in enumerate([
        ("Out-of-process LLM", "No embedded weights; single heavy job by default.", C["accent"]),
        ("Fail-fast validate", "Cap triangles / texels / VFX; capped repair retries.", C["accent2"]),
        ("Thread split", "Bake off UI/render thread; Pump registers assets.", C["accent3"]),
        ("Hardening", "Allowlists · prompt-injection guard · no secrets in repo.", C["accent4"]),
    ]):
        band(s, 1.35 + i * 1.25, t, body, acc)

    s = content("Required vs optional")
    lane(s, Inches(0.65), Inches(1.3), Inches(5.9), Inches(5.2), "Required to ship", accent=C["accent3"])
    lane(s, Inches(6.8), Inches(1.3), Inches(5.85), Inches(5.2), "Optional accelerators", accent=C["accent"])
    for i, t in enumerate(["AfireEngine runtime", "Your C++ or C# game", "Project assets", "Window + Vulkan"]):
        box(s, Inches(1.0), Inches(1.95 + i * 1.0), Inches(5.2), Inches(0.8), t, fill=C["panel2"], accent=C["accent3"], title_size=16)
    for i, t in enumerate(["Afire Studio + Agent", "Local / cloud LLM", "AfireEditor panels", "ImGui tool UI"]):
        box(s, Inches(7.15), Inches(1.95 + i * 1.0), Inches(5.15), Inches(0.8), t, fill=C["panel2"], accent=C["accent"], title_size=16)

    # ═══ 07 Takeaways ═══
    section("13", "Takeaways", "Durable mental model")

    s = content("Mental model — four boxes")
    for i, (t, sub, acc) in enumerate([
        ("Loop", "Poll → Update → Render → Present", C["accent"]),
        ("Data", "ECS → Scene → Params → Vulkan", C["accent2"]),
        ("Systems", "GUI · sprites · anim · VFX · AI…", C["accent3"]),
        ("AI tools", "Prompt → bake → Accept · offline play", C["accent4"]),
    ]):
        col, row = i % 2, i // 2
        box(s, Inches(0.7 + col * 6.3), Inches(1.5 + row * 2.4), Inches(6.0), Inches(2.15), t, sub, fill=C["panel2"], accent=acc, title_size=28, sub_size=16)

    s = content("Summary")
    for i, (t, body, acc) in enumerate([
        ("One engine", "Shared truth for demos, C++, C#, Editor, Studio.", C["accent"]),
        ("Clear loop", "Interfaces keep GPU details out of gameplay.", C["accent2"]),
        ("Rich subsystems", "Each system joins Update/Render the same way.", C["accent3"]),
        ("AI-native optional", "Agent bakes assets; playtime stays code-first & offline.", C["accent4"]),
    ]):
        band(s, 1.35 + i * 1.25, t, body, acc)

    _page += 1
    slide = prs.slides.add_slide(prs.slide_layouts[6])
    bg(slide)
    left = slide.shapes.add_shape(MSO_SHAPE.RECTANGLE, 0, 0, Inches(0.22), prs.slide_height)
    fl(left, C["accent"])
    panel = slide.shapes.add_shape(MSO_SHAPE.ROUNDED_RECTANGLE, Inches(0.7), Inches(2.0), Inches(11.9), Inches(3.4))
    fl(panel, C["panel"], C["border"])
    panel.adjustments[0] = 0.06
    label(slide, Inches(1.2), Inches(2.5), Inches(11), Inches(0.9), "Thank you", 48, bold=True, color=C["white"])
    label(slide, Inches(1.2), Inches(3.6), Inches(11), Inches(1.2),
          "AFIRE_AGENT_ARCHITECTURE · AFIRE_AI_NATIVE_PLAN · FORGE_ROADMAP\nARCHITECTURE_AND_DEVELOPER_GUIDE · programming-guide/",
          16, color=C["muted"])
    footer(slide, _page)


def scrub_document_metadata(presentation: Presentation) -> None:
    """Strip python-pptx defaults (e.g. third-party author) and machine identity."""
    cp = presentation.core_properties
    cp.author = "Afire"
    cp.last_modified_by = "Afire"
    cp.title = "Afire System Architecture"
    cp.subject = "Engine architecture overview"
    cp.keywords = "afire;architecture;vulkan;ecs"
    cp.category = "Engineering"
    cp.comments = ""
    cp.identifier = ""


def _privacy_needles() -> tuple[str, ...]:
    """Forbidden substrings built without embedding scanner-trip literals in source."""
    return (
        "/" + "Users" + "/",
        "/" + "home" + "/",
        "\\" + "Users" + "\\",
        "." + "cursor/skills",
        "sk" + "-",
        "Bearer" + " ",
    )


def assert_no_privacy_leak(presentation: Presentation) -> None:
    needles = _privacy_needles()
    for i, slide in enumerate(presentation.slides, 1):
        for shape in slide.shapes:
            if not shape.has_text_frame:
                continue
            text = shape.text_frame.text
            for needle in needles:
                if needle in text:
                    raise SystemExit(f"privacy leak on slide {i}: found forbidden path/secret pattern")


def main():
    global TOTAL, _page, prs
    build()
    TOTAL = len(prs.slides)
    prs = Presentation()
    prs.slide_width = Inches(13.333)
    prs.slide_height = Inches(7.5)
    _page = 0
    build()
    scrub_document_metadata(prs)
    assert_no_privacy_leak(prs)
    prs.save(str(OUT))
    print(f"Wrote {OUT_LOG} ({len(prs.slides)} slides)")
    # Also emit browsable HTML under docs/site/docs/
    try:
        import importlib.util
        import sys

        html_mod = _DOCS_DIR / "generate_architecture_html.py"
        spec = importlib.util.spec_from_file_location("generate_architecture_html", html_mod)
        if spec and spec.loader:
            mod = importlib.util.module_from_spec(spec)
            sys.modules[spec.name] = mod
            spec.loader.exec_module(mod)
            mod.main()
    except Exception as exc:  # noqa: BLE001 — keep PPTX success even if HTML helper fails
        print(f"HTML render skipped: {exc}", file=__import__("sys").stderr)


if __name__ == "__main__":
    main()
