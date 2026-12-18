// SPDX-License-Identifier: AGPL-3.0-or-later
// Draws the repository's link card (1280x640) and README banner (1280x400) as SVG, then renders
// each to PNG: cargo run --release --bin make-images -- <folder>, run in src/assets.
use render::{FONT, Renderer};
use std::{env, error::Error, fs, path::Path};

const TITLE: &str = "dead-space-2008-fixes";
const DESCRIPTION: &str = "Dead Space (2008) on PC as on the Xbox 360";
const CHIPS: [&str; 4] = ["30 FPS cap", "Stick range", "HDTV brightness", "Hide Continue"];

fn waves(w: f64, h: f64) -> String {
    let n = 7;
    let mut paths = Vec::new();
    for i in 0..n {
        let fi = i as f64;
        let y = h * (0.42 + fi * 0.055);
        let a = h * (0.10 + fi * 0.012);
        let d = format!(
            "M -50 {y:.0} C {:.0} {:.0}, {:.0} {:.0}, {:.0} {:.0} S {:.0} {:.0}, {:.0} {y:.0}",
            w * 0.25,
            y - a,
            w * 0.45,
            y + a,
            w * 0.7,
            y - a * 0.4,
            w + 50.0,
            y + a * 0.6,
            w + 80.0
        );
        let op = 0.05 + 0.025 * (n - i) as f64;
        paths.push(format!(
            r##"<path d="{d}" fill="none" stroke="#9cc4ff" stroke-opacity="{op:.2}" stroke-width="{:.1}"/>"##,
            1.6 + fi * 0.4
        ));
    }
    paths.join("\n")
}

fn stick(cx: f64, cy: f64, s: f64) -> String {
    // A thumbstick seen from above, pushed past its dead zone, with three arcs where it leans.
    let polar = |r: f64, deg: f64| {
        let a = deg.to_radians();
        (cx + r * s * a.cos(), cy + r * s * a.sin())
    };
    let mut parts = Vec::new();
    for (i, r) in [122.0, 144.0, 166.0].into_iter().enumerate() {
        let ((x1, y1), (x2, y2)) = (polar(r, -62.0), polar(r, -8.0));
        parts.push(format!(
            r##"<path d="M {x1:.0} {y1:.0} A {:.0} {:.0} 0 0 1 {x2:.0} {y2:.0}" fill="none" stroke="#3d8bff" stroke-opacity="{:.2}" stroke-width="{:.1}" stroke-linecap="round"/>"##,
            r * s, r * s, 0.9 - i as f64 * 0.25, 7.0 * s
        ));
    }
    parts.push(format!(
        r##"<circle cx="{cx:.0}" cy="{cy:.0}" r="{:.0}" fill="#ffffff" fill-opacity="0.05" stroke="#9cc4ff" stroke-opacity="0.45" stroke-width="{:.1}"/>"##,
        100.0 * s, 3.0 * s
    ));
    parts.push(format!(
        r##"<circle cx="{cx:.0}" cy="{cy:.0}" r="{:.0}" fill="#3d8bff" fill-opacity="0.18" stroke="#3d8bff" stroke-opacity="0.9" stroke-width="{:.1}" stroke-dasharray="{:.1} {:.1}"/>"##,
        38.0 * s, 4.0 * s, 9.0 * s, 7.0 * s
    ));
    let (hx, hy) = polar(52.0, -35.0);
    parts.push(format!(
        r##"<circle cx="{:.0}" cy="{:.0}" r="{:.0}" fill="#050b16" fill-opacity="0.45"/>"##,
        hx + 4.0 * s, hy + 7.0 * s, 50.0 * s
    ));
    parts.push(format!(
        r##"<circle cx="{hx:.0}" cy="{hy:.0}" r="{:.0}" fill="#e8eef8"/>"##,
        50.0 * s
    ));
    parts.push(format!(
        r##"<circle cx="{hx:.0}" cy="{hy:.0}" r="{:.0}" fill="none" stroke="#b9c6dc" stroke-width="{:.1}"/>"##,
        36.0 * s, 6.0 * s
    ));
    parts.join("\n")
}

fn chips(x: f64, mut y: f64, size: f64, gap: f64, limit: f64) -> String {
    let (mut parts, mut cx) = (Vec::new(), x);
    for c in CHIPS {
        let w = c.len() as f64 * size * 0.56 + size * 1.4;
        if cx + w > limit {
            (cx, y) = (x, y + size * 2.4);
        }
        parts.push(format!(
            r##"<rect x="{cx:.0}" y="{y:.0}" width="{w:.0}" height="{:.0}" rx="{:.0}" fill="#ffffff" fill-opacity="0.07" stroke="#9cc4ff" stroke-opacity="0.35"/>"##,
            size * 1.9, size * 0.95
        ));
        parts.push(format!(
            r##"<text x="{:.0}" y="{:.0}" font-family="{FONT}" font-size="{size:.0}" fill="#d6e2f5" text-anchor="middle">{c}</text>"##,
            cx + w / 2.0, y + size * 1.28
        ));
        cx += w + gap;
    }
    parts.join("\n")
}

struct Card {
    w: f64,
    h: f64,
    title_size: f64,
    sub_size: f64,
    chip_size: f64,
    tx: f64,
    ty: f64,
    stick: (f64, f64, f64),
    limit: f64,
}

fn card(c: &Card) -> String {
    let (w, h, tx, ty, sub_size, title_size) = (c.w, c.h, c.tx, c.ty, c.sub_size, c.title_size);
    let chip_y = ty + sub_size * 3.15 + c.chip_size * 0.6;
    format!(
        r##"<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}">
<defs><linearGradient id="bg" x1="0" y1="0" x2="1" y2="1">
<stop offset="0" stop-color="#07101f"/><stop offset="0.6" stop-color="#0c1d3d"/><stop offset="1" stop-color="#123a73"/>
</linearGradient></defs>
<rect width="{w}" height="{h}" fill="url(#bg)"/>
{}
{}
<text x="{tx}" y="{ty}" font-family="{FONT}" font-weight="700" font-size="{title_size}" fill="#ffffff">{TITLE}</text>
<text x="{}" y="{:.0}" font-family="{FONT}" font-size="{sub_size}" fill="#c3d3ea">{DESCRIPTION}</text>
{}
</svg>
"##,
        waves(w, h),
        stick(c.stick.0, c.stick.1, c.stick.2),
        tx + 3.0,
        ty + sub_size * 1.7,
        chips(tx, chip_y, c.chip_size, c.chip_size * 0.8, c.limit)
    )
}

fn main() -> Result<(), Box<dyn Error>> {
    let out = env::args().nth(1).ok_or("usage: make-images <folder>")?;
    let renderer = Renderer::default();
    let social = Card {
        w: 1280.0,
        h: 640.0,
        title_size: 78.0,
        sub_size: 30.0,
        chip_size: 22.0,
        tx: 80.0,
        ty: 275.0,
        stick: (1065.0, 330.0, 1.05),
        limit: 920.0,
    };
    let banner = Card {
        w: 1280.0,
        h: 400.0,
        title_size: 64.0,
        sub_size: 25.0,
        chip_size: 20.0,
        tx: 70.0,
        ty: 165.0,
        stick: (1110.0, 215.0, 0.8),
        limit: 1000.0,
    };
    for (name, svg, zoom) in [
        ("social-preview", card(&social), 1.0),
        ("readme-banner", card(&banner), 2.0),
    ] {
        let out = Path::new(&out);
        fs::write(out.join(format!("{name}.svg")), &svg)?;
        renderer
            .render(&svg, zoom)
            .save_png(out.join(format!("{name}.png")))?;
    }
    Ok(())
}
