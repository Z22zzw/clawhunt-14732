#!/usr/bin/env python3
"""Generate all placeholder art for Luming Camp Fighter procedurally.

Everything is drawn from primitives (rect/circle/polygon) by this
script - no external images, fonts, or third-party assets. Re-run:
    python3 tools/generate_procedural_assets.py
Outputs SVG files under assets/procedural/ (import into UE as textures
via any SVG->PNG rasteriser, or use as reference for Paper2D sprites;
the shipped greybox itself uses UE engine basic shapes).
"""
from pathlib import Path

OUT = Path(__file__).resolve().parents[1] / "assets" / "procedural"


def camp_background() -> str:
    # Night camp: sky, moon, pine silhouettes, tents, gate, watch fire.
    pines = "".join(
        f'<polygon points="{x},420 {x+45},250 {x+90},420" fill="#14301f"/>'
        f'<rect x="{x+38}" y="420" width="14" height="40" fill="#2a1a10"/>'
        for x in range(-40, 1280, 130))
    stars = "".join(
        f'<circle cx="{(i*173) % 1280}" cy="{(i*67) % 220 + 20}" r="2" fill="#dfe8ff"/>'
        for i in range(60))
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="1280" height="720" viewBox="0 0 1280 720">
<rect width="1280" height="720" fill="#0d1830"/>
{stars}
<circle cx="1080" cy="110" r="52" fill="#f2e6c8"/>
<circle cx="1058" cy="96" r="46" fill="#0d1830"/>
{pines}
<rect y="460" width="1280" height="260" fill="#1d2b1a"/>
<polygon points="120,460 300,300 480,460" fill="#7a4a26"/>
<polygon points="300,300 480,460 380,460" fill="#5d371c"/>
<polygon points="820,460 990,320 1160,460" fill="#6b5a2e"/>
<polygon points="990,320 1160,460 1060,460" fill="#4f421f"/>
<rect x="70" y="240" width="26" height="260" fill="#4a2f18"/>
<rect x="1184" y="240" width="26" height="260" fill="#4a2f18"/>
<rect x="50" y="216" width="1180" height="26" fill="#5d3a1e"/>
<polygon points="600,520 640,430 680,520" fill="#e07b2a"/>
<polygon points="618,520 640,462 662,520" fill="#f2b13c"/>
<rect x="586" y="518" width="108" height="14" fill="#3a2412"/>
<ellipse cx="640" cy="640" rx="560" ry="46" fill="#24351f"/>
</svg>'''


def fighter(name: str, body: str, accent: str, horn: bool) -> str:
    horns = ('<polygon points="118,58 96,6 132,44" fill="#e8dcc0"/>'
             '<polygon points="182,58 204,6 168,44" fill="#e8dcc0"/>') if horn else ""
    return f'''<svg xmlns="http://www.w3.org/2000/svg" width="300" height="420" viewBox="0 0 300 420">
<!-- {name}: original procedural silhouette, primitives only -->
{horns}
<circle cx="150" cy="82" r="42" fill="{accent}"/>
<rect x="104" y="118" width="92" height="150" rx="26" fill="{body}"/>
<rect x="188" y="140" width="86" height="30" rx="15" fill="{body}"/>
<circle cx="282" cy="155" r="22" fill="{accent}"/>
<rect x="112" y="262" width="30" height="128" rx="12" fill="{body}"/>
<rect x="162" y="262" width="30" height="128" rx="12" fill="{body}"/>
<rect x="104" y="386" width="48" height="16" rx="6" fill="#222222"/>
<rect x="154" y="386" width="48" height="16" rx="6" fill="#222222"/>
<circle cx="166" cy="76" r="6" fill="#141414"/>
</svg>'''


def move_icons() -> str:
    icons = [("快拳", "#3f8fd2"), ("重击", "#d25a3f"),
             ("必杀", "#8a5fd2"), ("扫腿", "#3fae6a")]
    cells = "".join(
        f'<g transform="translate({i*160},0)">'
        f'<rect width="140" height="140" rx="18" fill="{c}"/>'
        f'<circle cx="70" cy="58" r="26" fill="#ffffff" opacity="0.85"/>'
        f'<text x="70" y="122" font-size="30" text-anchor="middle" '
        f'fill="#ffffff">{label}</text></g>'
        for i, (label, c) in enumerate(icons))
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="640" height="140" '
            f'viewBox="0 0 640 140">{cells}</svg>')


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    files = {
        "camp_background.svg": camp_background(),
        "fighter_player.svg": fighter("守营人·阿鹿", "#2f6fb2", "#e8c39a", horn=True),
        "fighter_stage1.svg": fighter("闯营野猪傀儡", "#8c4a26", "#c99a6a", horn=False),
        "fighter_stage2.svg": fighter("林间猎手傀儡", "#2e7a45", "#d8b98a", horn=False),
        "fighter_stage3.svg": fighter("夜巡首领·老獾", "#4a3d8c", "#cfc4e8", horn=True),
        "move_icons.svg": move_icons(),
    }
    for name, content in files.items():
        (OUT / name).write_text(content, encoding="utf-8")
        print(f"wrote {OUT / name} ({len(content)} bytes)")


if __name__ == "__main__":
    main()
