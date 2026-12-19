//! `emb2dgen image`: a picture as C source.
//!
//! Every format becomes an `emb_2d_image_dsc_t`, drawn by the one function
//! `emb_2d_draw_image()`:
//! * `a1 a2 a4 a8`  coverage mask, painted in one color
//! * `index1 index2 index4 index8`  packed indices into a straight-alpha ARGB8888 palette
//! * `rgb565`, `rgb565-key`, `rgb888`, `argb8888`   true color

use crate::emit::{
    array, check_ident, fail, header_source, ident_from_path, output_path, pack, pack_samples,
    write_pair, Result,
};
use clap::{Args as ClapArgs, ValueEnum};
use std::collections::BTreeMap;
use std::path::PathBuf;

#[derive(Clone, Copy, PartialEq, ValueEnum)]
pub enum Format {
    A1,
    A2,
    A4,
    A8,
    Rgb565,
    Rgb565Key,
    Rgb888,
    Argb8888,
    /// 1 bit palette index with up to 2 colors
    Index1,
    /// 2 bit palette index with up to 4 colors
    Index2,
    /// 4 bit palette index with up to 16 colors
    Index4,
    /// 8 bit palette index with up to 256 colors
    Index8,
}

#[derive(Clone, Copy, ValueEnum)]
pub enum Source {
    /// The alpha channel if the picture has transparency, else the luminance
    Auto,
    Alpha,
    Luma,
}

#[derive(ClapArgs)]
pub struct Args {
    /// Picture: PNG, JPEG, BMP or GIF
    input: PathBuf,
    /// Pixel format
    #[arg(short, long, value_enum)]
    format: Format,
    /// C name of the generated object [default: the file name]
    #[arg(short, long)]
    name: Option<String>,
    /// Output .c file; a matching .h is written next to it [default: <name>.c]
    #[arg(short, long)]
    output: Option<PathBuf>,

    /// a1..a8: what the coverage is made from
    #[arg(long, value_enum, default_value = "auto")]
    mask_from: Source,
    /// a1..a8: use 255 - coverage
    #[arg(long)]
    invert: bool,
    /// rgb565, rgb565-key, rgb888: color that transparent pixels are blended onto (RRGGBB)
    #[arg(long, default_value = "000000", value_parser = parse_rgb)]
    background: [u8; 3],
    /// rgb565-key: the color key (RRGGBB)
    #[arg(long, default_value = "FF00FF", value_parser = parse_rgb)]
    key: [u8; 3],
    /// rgb565-key: pixels with alpha below this become the key
    #[arg(long, default_value_t = 128)]
    alpha_threshold: u8,
    /// rgb565, rgb565-key: swap the two bytes of every pixel (EMB_2D_COLOR_SWAP)
    #[arg(long)]
    swap: bool,
}

fn parse_rgb(text: &str) -> std::result::Result<[u8; 3], String> {
    let hex = text.trim_start_matches('#');
    if hex.len() != 6 {
        return Err("expected RRGGBB".into());
    }
    let v = u32::from_str_radix(hex, 16).map_err(|_| "expected RRGGBB")?;
    Ok([(v >> 16) as u8, (v >> 8) as u8, v as u8])
}

type Rgba = [u8; 4];

fn luma(p: &Rgba) -> u8 {
    ((299 * p[0] as u32 + 587 * p[1] as u32 + 114 * p[2] as u32 + 500) / 1000) as u8
}

/// `p` over `background`, as opaque RGB
fn over(p: &Rgba, background: [u8; 3]) -> [u8; 3] {
    let a = p[3] as u32;
    let mix = |c: u8, b: u8| ((c as u32 * a + b as u32 * (255 - a) + 127) / 255) as u8;
    [mix(p[0], background[0]), mix(p[1], background[1]), mix(p[2], background[2])]
}

pub fn rgb565(c: [u8; 3]) -> u16 {
    let scale = |v: u8, max: u32| ((v as u32 * max + 127) / 255) as u16;
    (scale(c[0], 31) << 11) | (scale(c[1], 63) << 5) | scale(c[2], 31)
}

/// The mask values (0..=255), one per pixel
fn mask_values(pixels: &[Rgba], from: Source, invert: bool) -> Vec<u8> {
    let use_alpha = match from {
        Source::Alpha => true,
        Source::Luma => false,
        Source::Auto => pixels.iter().any(|p| p[3] != 255),
    };
    pixels
        .iter()
        .map(|p| {
            let v = if use_alpha { p[3] } else { luma(p) };
            if invert { 255 - v } else { v }
        })
        .collect()
}

fn argb([r, g, b, a]: Rgba) -> u32 {
    u32::from_be_bytes([a, r, g, b])
}

fn palette_color(pixel: Rgba) -> Rgba {
    if pixel[3] == 0 { [0; 4] } else { pixel }
}

/// Median cut over the distinct RGBA colors, weighted by their pixel counts.
fn indexed(pixels: &[Rgba], width: usize, height: usize, bpp: u32) -> (Vec<u8>, Vec<u32>) {
    let max_colors = 1usize << bpp;
    let mut histogram = BTreeMap::new();
    for &pixel in pixels {
        *histogram.entry(palette_color(pixel)).or_insert(0usize) += 1;
    }
    let mut colors: Vec<_> = histogram.into_iter().collect();
    let mut first = 0;
    let mut palette = Vec::with_capacity(max_colors);
    let mut indices = BTreeMap::new();

    // Keep fully transparent pixels exact, even when the remaining colors are quantized.
    if colors[0].0 == [0; 4] {
        palette.push(0);
        indices.insert([0; 4], 0);
        first = 1;
    }

    let mut boxes = Vec::new();
    if first < colors.len() {
        boxes.push((first, colors.len()));
    }
    while boxes.len() + palette.len() < max_colors {
        let split = boxes
            .iter()
            .enumerate()
            .filter(|(_, (start, end))| end - start > 1)
            .map(|(i, &(start, end))| {
                let mut min = [u8::MAX; 4];
                let mut max = [u8::MIN; 4];
                let mut count = 0u64;
                for &(color, weight) in &colors[start..end] {
                    for channel in 0..4 {
                        min[channel] = min[channel].min(color[channel]);
                        max[channel] = max[channel].max(color[channel]);
                    }
                    count += weight as u64;
                }
                let channel = (0..4).max_by_key(|&c| max[c] - min[c]).unwrap();
                let score = count * u64::from(max[channel] - min[channel]);
                (score, i, channel, count)
            })
            .max();
        let Some((_, i, channel, count)) = split else { break };
        let (start, end) = boxes[i];
        colors[start..end].sort_unstable_by_key(|&(color, _)| (color[channel], color));
        let mut sum = 0u64;
        let middle = colors[start..end - 1]
            .iter()
            .position(|&(_, weight)| {
                sum += weight as u64;
                sum >= (count + 1) / 2
            })
            .map_or(end - 1, |offset| start + offset + 1);
        boxes[i].1 = middle;
        boxes.push((middle, end));
    }

    for (start, end) in boxes {
        let mut sum = [0u64; 4];
        let mut count = 0u64;
        let index = palette.len() as u8;
        for &(color, weight) in &colors[start..end] {
            indices.insert(color, index);
            count += weight as u64;
            for channel in 0..4 {
                sum[channel] += u64::from(color[channel]) * weight as u64;
            }
        }
        palette.push(argb(sum.map(|v| ((v + count / 2) / count) as u8)));
    }

    let data = pack_samples(width, height, bpp, |i| indices[&palette_color(pixels[i])]);
    (data, palette)
}

pub fn run(args: Args) -> Result<()> {
    let name = args.name.clone().unwrap_or_else(|| ident_from_path(&args.input));
    check_ident(&name)?;

    let picture = image::open(&args.input)?.to_rgba8();
    let (w, h) = picture.dimensions();
    if w == 0 || h == 0 || w > 32767 || h > 32767 {
        return fail(format!("{w}x{h} is outside the 1..=32767 range of emb_2d_value_t"));
    }
    let pixels: Vec<Rgba> = picture.pixels().map(|p| p.0).collect();
    let command = format!(
        "emb2dgen image {} --format {} --name {name}",
        args.input.file_name().and_then(|f| f.to_str()).unwrap_or("?"),
        args.format.to_possible_value().unwrap().get_name()
    );

    let (include, ctype, data, init) = match args.format {
        Format::A1 | Format::A2 | Format::A4 | Format::A8 => {
            let bpp = match args.format {
                Format::A1 => 1,
                Format::A2 => 2,
                Format::A4 => 4,
                _ => 8,
            };
            let values = mask_values(&pixels, args.mask_from, args.invert);
            let packed = pack(&values, w as usize, h as usize, bpp);
            (
                "emb_2d_image_dsc.h",
                "emb_2d_image_dsc_t",
                array(&format!("{name}_data"), "uint8_t", &packed, 2, 16),
                format!(
                    "    .pvData    = {name}_data,\n    .tSize     = {{{w}, {h}}},\n    .chFormat  = EMB_2D_IMAGE_A{bpp},\n"
                ),
            )
        }
        Format::Rgb565 | Format::Rgb565Key => {
            let keyed = args.format == Format::Rgb565Key;
            let key = rgb565(args.key);
            let words: Vec<u16> = pixels
                .iter()
                .map(|p| {
                    let c = if keyed && p[3] < args.alpha_threshold {
                        key
                    } else {
                        let c = rgb565(over(p, args.background));
                        // an opaque pixel must not become transparent by accident
                        if keyed && c == key { c ^ 1 } else { c }
                    };
                    if args.swap { c.swap_bytes() } else { c }
                })
                .collect();
            let key_word = if args.swap { key.swap_bytes() } else { key };
            let (format, key_init) = if keyed {
                ("EMB_2D_IMAGE_RGB565_KEY", format!("    .wColorKey = 0x{key_word:04X}U,\n"))
            } else {
                ("EMB_2D_IMAGE_RGB565", String::new())
            };
            (
                "emb_2d_image_dsc.h",
                "emb_2d_image_dsc_t",
                array(&format!("{name}_data"), "uint16_t", &words, 4, 12),
                format!(
                    "    .pvData    = {name}_data,\n    .tSize     = {{{w}, {h}}},\n    .chFormat  = {format},\n{key_init}"
                ),
            )
        }
        Format::Rgb888 => {
            let bytes: Vec<u8> = pixels.iter().flat_map(|p| over(p, args.background)).collect();
            (
                "emb_2d_image_dsc.h",
                "emb_2d_image_dsc_t",
                array(&format!("{name}_data"), "uint8_t", &bytes, 2, 15),
                format!(
                    "    .pvData    = {name}_data,\n    .tSize     = {{{w}, {h}}},\n    .chFormat  = EMB_2D_IMAGE_RGB888,\n"
                ),
            )
        }
        Format::Argb8888 => {
            let words: Vec<u32> = pixels.iter().copied().map(argb).collect();
            (
                "emb_2d_image_dsc.h",
                "emb_2d_image_dsc_t",
                array(&format!("{name}_data"), "uint32_t", &words, 8, 8),
                format!(
                    "    .pvData    = {name}_data,\n    .tSize     = {{{w}, {h}}},\n    .chFormat  = EMB_2D_IMAGE_ARGB8888,\n"
                ),
            )
        }
        Format::Index1 | Format::Index2 | Format::Index4 | Format::Index8 => {
            let bpp = match args.format {
                Format::Index1 => 1,
                Format::Index2 => 2,
                Format::Index4 => 4,
                _ => 8,
            };
            let (packed, palette) = indexed(&pixels, w as usize, h as usize, bpp);
            let data = array(&format!("{name}_data"), "uint8_t", &packed, 2, 16);
            let table = array(&format!("{name}_palette"), "uint32_t", &palette, 8, 8);
            (
                "emb_2d_image_dsc.h",
                "emb_2d_image_dsc_t",
                format!("{data}\n{table}"),
                format!(
                    "    .pvData         = {name}_data,\n    .tSize          = {{{w}, {h}}},\n    .chFormat       = EMB_2D_IMAGE_I{bpp},\n    .pwPalette      = {name}_palette,\n    .hwPaletteCount = {},\n",
                    palette.len()
                ),
            )
        }
    };

    let source = format!(
        "{}\n#include \"{}.h\"\n\n{data}\nconst {ctype} {name} = {{\n{init}}};\n",
        crate::emit::banner(&command),
        output_path(&args.output, &name).file_stem().and_then(|s| s.to_str()).unwrap_or(&name),
    );
    let header = header_source(&command, &name, include, ctype);
    write_pair(&output_path(&args.output, &name), &source, Some(&header))?;
    println!("{w}x{h} {}", args.format.to_possible_value().unwrap().get_name());
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn indexed_quantization_respects_capacity_and_preserves_transparency() {
        let colors: Vec<_> = (0..257).map(|i| [(i % 256) as u8, (i / 256) as u8, 80, 255]).collect();
        let mut pixels = vec![[200, 50, 80, 0]];
        pixels.extend_from_slice(&colors);
        for bpp in [1, 2, 4, 8] {
            let (data, palette) = indexed(&pixels, pixels.len(), 1, bpp);
            assert_eq!(palette.len(), 1 << bpp);
            assert_eq!(data[0] >> (8 - bpp), 0);
            assert_eq!(palette[0], 0);
            assert!(palette[1..].iter().all(|entry| entry >> 24 == 255));
            for x in 1..pixels.len() {
                let bit = x * bpp as usize;
                let shift = 8 - bpp as usize - (bit & 7);
                let index = (data[bit >> 3] >> shift) & ((1u16 << bpp) - 1) as u8;
                assert_ne!(index, 0);
            }
        }
        assert_eq!(indexed(&[[80, 90, 10, 0]], 1, 1, 8), (vec![0], vec![0]));
    }

    #[test]
    fn indexed_keeps_exact_entries_when_one_color_dominates() {
        let rare = [0, 50, 80, 128];
        let common = [255, 50, 80, 255];
        let pixels = [rare, common, common, common, common];
        let (data, palette) = indexed(&pixels, 5, 1, 1);
        assert_eq!(palette, [argb(rare), argb(common)]);
        assert_eq!(data, [0b0111_1000]);
    }

    #[test]
    fn rgb565_endpoints_and_rounding() {
        assert_eq!(rgb565([0, 0, 0]), 0x0000);
        assert_eq!(rgb565([255, 255, 255]), 0xFFFF);
        assert_eq!(rgb565([255, 0, 255]), 0xF81F);
        assert_eq!(rgb565([255, 0, 0]), 0xF800);
    }

    #[test]
    fn transparent_pixels_blend_onto_the_background() {
        assert_eq!(over(&[200, 100, 50, 0], [1, 2, 3]), [1, 2, 3]);
        assert_eq!(over(&[200, 100, 50, 255], [1, 2, 3]), [200, 100, 50]);
        assert_eq!(over(&[255, 255, 255, 128], [0, 0, 0]), [128, 128, 128]);
    }

    #[test]
    fn mask_source_auto_picks_alpha_only_when_there_is_transparency() {
        let opaque = [[255, 255, 255, 255], [0, 0, 0, 255]];
        assert_eq!(mask_values(&opaque, Source::Auto, false), vec![255, 0]);
        let clear = [[255, 255, 255, 40], [0, 0, 0, 255]];
        assert_eq!(mask_values(&clear, Source::Auto, false), vec![40, 255]);
        assert_eq!(mask_values(&clear, Source::Auto, true), vec![215, 0]);
    }

    #[test]
    fn rgb_parser() {
        assert_eq!(parse_rgb("FF00ff"), Ok([255, 0, 255]));
        assert_eq!(parse_rgb("#102030"), Ok([16, 32, 48]));
        assert!(parse_rgb("F0").is_err());
    }
}
