//! `emb2dgen corner`: the rounded-corner anti-aliasing cache that
//! `EMB_2D_MASK_MODE == 1` reads, `src/mask/emb_2d_mask_rounded_rect_cache.c`.

use crate::emit::{banner, fail, Result};
use clap::Args as ClapArgs;
use std::fs;
use std::path::PathBuf;

#[derive(ClapArgs)]
pub struct Args {
    /// Largest corner radius to generate, 0..=32767
    #[arg(long, default_value_t = 255)]
    max_radius: u32,
    /// Output file [default: emb_2d_mask_rounded_rect_cache.c]
    #[arg(short, long)]
    output: Option<PathBuf>,
    /// Do not write: fail when the file differs from what would be generated
    #[arg(long)]
    check: bool,
}

/// A8 coverage of pixel (x, y) in the corner of a circle of `radius`: a linear
/// ramp over one pixel across the circle edge. The same formula as
/// `emb_2d_mask_rounded_rect_get_pixel_coverage` in analytic mode.
fn coverage(radius: i64, x: i64, y: i64) -> u8 {
    if radius == 0 || x >= radius || y >= radius {
        return 255;
    }
    let dx = 2 * (radius - x) - 1;
    let dy = 2 * (radius - y) - 1;
    let numerator = (2 * radius + 1).pow(2) - dx * dx - dy * dy;
    let denominator = 8 * radius;
    if numerator <= 0 {
        0
    } else if numerator >= denominator {
        255
    } else {
        ((numerator * 255 + denominator / 2) / denominator) as u8
    }
}

fn block(radius: u32, lines: Vec<String>) -> Vec<String> {
    if radius == 0 {
        return lines;
    }
    let mut out = vec![format!("#if EMB_2D_MASK_CACHE_MAX_RADIUS >= {radius}")];
    out.extend(lines);
    out.push("#endif".into());
    out
}

fn source(max_radius: u32) -> String {
    // Per radius: its row descriptors and its partial A8 values.
    let mut offsets = Vec::new();
    let mut rows = Vec::new();
    let mut values = Vec::new();
    let (mut row_offset, mut value_offset) = (0u64, 0u64);

    for radius in 0..=max_radius {
        let r = radius as i64;
        let mut radius_rows = Vec::new();
        let mut radius_values: Vec<u8> = Vec::new();
        for y in 0..r.max(1) {
            let mut first_x = r;
            while first_x > 0 && coverage(r, first_x - 1, y) > 0 {
                first_x -= 1;
            }
            let offset = value_offset + radius_values.len() as u64;
            let mut x = first_x;
            while x < r && coverage(r, x, y) < 255 {
                radius_values.push(coverage(r, x, y));
                x += 1;
            }
            radius_rows.push(format!("    {{ {first_x}, {}, {offset}U }},", x - first_x));
        }
        offsets.push(block(radius, vec![format!("    {row_offset}U,")]));
        row_offset += radius_rows.len() as u64;
        value_offset += radius_values.len() as u64;
        rows.push(block(radius, radius_rows));
        values.push((radius, radius_values));
    }

    let mut lines: Vec<String> = vec![
        banner(&format!("emb2dgen corner --max-radius {max_radius}")).trim_end().into(),
        String::new(),
        "#include \"./mask/emb_2d_mask_rounded_rect_cache.h\"".into(),
        String::new(),
        "#if EMB_2D_MASK_MODE == 1".into(),
        String::new(),
        format!("#define EMB_2D_MASK_GENERATED_MAX_RADIUS {max_radius}"),
        "#if (EMB_2D_MASK_CACHE_MAX_RADIUS < 0) || \\".into(),
        "    (EMB_2D_MASK_CACHE_MAX_RADIUS > EMB_2D_MASK_GENERATED_MAX_RADIUS)".into(),
        "#   error \"Regenerate emb_2d_mask_rounded_rect_cache.c for EMB_2D_MASK_CACHE_MAX_RADIUS\""
            .into(),
        "#endif".into(),
        String::new(),
        "static const uint32_t s_wRadiusOffsets[] = {".into(),
    ];
    lines.extend(offsets.into_iter().flatten());
    lines.extend(["};".into(), String::new()]);
    lines.push("static const emb_2d_mask_round_row_t s_tRows[] = {".into());
    lines.extend(rows.into_iter().flatten());
    lines.extend(["};".into(), String::new()]);
    lines.push("static const uint8_t s_chValues[] = {".into());
    for (radius, v) in values.iter().filter(|(_, v)| !v.is_empty()) {
        let wrapped = v
            .chunks(16)
            .map(|c| format!("    {},", c.iter().map(u8::to_string).collect::<Vec<_>>().join(", ")))
            .collect();
        lines.extend(block(*radius, wrapped));
    }
    lines.extend([
        "#if EMB_2D_MASK_CACHE_MAX_RADIUS == 0".into(),
        "    0, /* Keep a valid array when only radius zero is configured. */".into(),
        "#endif".into(),
        "};".into(),
        String::new(),
        "const emb_2d_mask_round_cache_t emb_2d_mask_default_round_cache = {".into(),
        "    EMB_2D_MASK_CACHE_MAX_RADIUS,".into(),
        "    s_wRadiusOffsets,".into(),
        "    s_tRows,".into(),
        "    s_chValues,".into(),
        "};".into(),
        String::new(),
        "#endif /* EMB_2D_MASK_MODE == 1 */".into(),
        String::new(),
    ]);
    lines.join("\n")
}

pub fn run(args: Args) -> Result<()> {
    if args.max_radius > 32767 {
        return fail("--max-radius must be in 0..=32767");
    }
    let output = args
        .output
        .unwrap_or_else(|| PathBuf::from("emb_2d_mask_rounded_rect_cache.c"));
    let text = source(args.max_radius);
    let rows: usize = text.matches("{ ").count();

    if args.check {
        if fs::read_to_string(&output)? != text {
            return fail(format!("{} is stale: regenerate it", output.display()));
        }
        println!("{} is up to date (radii 0..={}, {rows} rows)", output.display(), args.max_radius);
    } else {
        crate::emit::write_pair(&output, &text, None)?;
        println!("radii 0..={}: {rows} row descriptors", args.max_radius);
    }
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn coverage_matches_the_runtime_formula() {
        // radius 2, pixel (0,0): dx = dy = 3, (25 - 9 - 9) * 255 / 16 rounded = 112
        assert_eq!(coverage(2, 0, 0), 112);
        assert_eq!(coverage(2, 2, 0), 255);
        assert_eq!(coverage(0, 0, 0), 255);
        assert_eq!(coverage(8, 1, 1), 0, "outside the circle");
        // radius 8, pixel (2,2): dx = dy = 11, (289 - 242) * 255 / 64 rounded = 187
        assert_eq!(coverage(8, 2, 2), 187);
        assert_eq!(coverage(8, 2, 5), coverage(8, 5, 2), "symmetric about the diagonal");
    }

    #[test]
    fn source_scales_with_the_radius_and_keeps_the_guard() {
        let small = source(4);
        assert!(small.contains("#define EMB_2D_MASK_GENERATED_MAX_RADIUS 4"));
        assert!(small.contains("#if EMB_2D_MASK_CACHE_MAX_RADIUS >= 4"));
        assert!(!small.contains(">= 5"));
        assert!(small.ends_with("*/\n"));
    }
}
