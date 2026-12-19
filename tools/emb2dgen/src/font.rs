//! `emb2dgen font`: the glyphs named in a text file, rasterized from a TrueType
//! or OpenType font into the `emb_2d_font_t` layout read by `emb_2d_draw_text()`.

use crate::emit::{
    banner_with, check_ident, fail, ident_from_path, output_path, pack, write_pair, Result,
};
use clap::{Args as ClapArgs, ValueEnum};
use std::collections::BTreeSet;
use std::fs;
use std::path::PathBuf;

#[derive(Clone, Copy, ValueEnum)]
pub enum Format {
    A1,
    A2,
    A4,
    A8,
}

#[derive(ClapArgs)]
pub struct Args {
    /// Font file: TTF or OTF
    font: PathBuf,
    /// UTF-8 text file; every distinct character in it becomes a glyph
    chars: PathBuf,
    /// Pixel size (em height) of the glyphs
    #[arg(short, long)]
    size: f32,
    /// Bits per pixel of the glyph bitmaps
    #[arg(short, long, value_enum)]
    format: Format,
    /// C name of the generated font [default: the font file name and size]
    #[arg(short, long)]
    name: Option<String>,
    /// Output .c file; a matching .h is written next to it [default: <name>.c]
    #[arg(short, long)]
    output: Option<PathBuf>,
}

/// One glyph, ready to print
struct Glyph {
    ch: char,
    code: u32,
    offset: usize,
    width: usize,
    height: usize,
    offset_x: i32,
    offset_y: i32,
    advance: i32,
}

fn to_u8(what: &str, ch: char, value: i32) -> Result<u8> {
    u8::try_from(value).or_else(|_| fail(format!("{what} {value} of U+{:04X} does not fit 0..=255", ch as u32)))
}

fn to_i8(what: &str, ch: char, value: i32) -> Result<i8> {
    i8::try_from(value).or_else(|_| fail(format!("{what} {value} of U+{:04X} does not fit -128..=127", ch as u32)))
}

/// A comment-safe rendering of the character
fn label(ch: char) -> String {
    if ch == ' ' {
        "U+0020 ' '".to_string()
    } else if ch.is_ascii_graphic() && !matches!(ch, '*' | '/' | '\\' | '\'') {
        format!("U+{:04X} '{ch}'", ch as u32)
    } else {
        format!("U+{:04X}", ch as u32)
    }
}

const BITMAP_BYTES_PER_LINE: usize = 12;
const SUMMARY_WIDTH: usize = 80;

/// The characters the font covers, written literally and wrapped into
/// comment lines under the banner.
fn char_lines(glyphs: &[Glyph], prefix: &str, indent: &str) -> Vec<String> {
    let mut lines = Vec::new();
    let mut line = String::from(prefix);
    let mut filled = false;
    for glyph in glyphs {
        let shown = match glyph.ch {
            ' ' => "' '".to_string(),
            c if c.is_control() => format!("\\x{:02X}", glyph.code),
            c => c.to_string(),
        };
        let too_long = line.chars().count() + shown.chars().count() > SUMMARY_WIDTH;
        // A literal `*/` would end the comment early, so break the line there.
        let closes_comment = line.ends_with('*') && shown.starts_with('/');
        if filled && (too_long || closes_comment) {
            lines.push(std::mem::replace(&mut line, String::from(indent)));
        }
        line.push_str(&shown);
        filled = true;
    }
    if filled || lines.is_empty() {
        lines.push(line);
    }
    lines
}

/// The packed bitmaps, grouped per glyph and labelled with the character and
/// its size so a glyph can be found and read without the glyph table.
fn bitmap_array(name: &str, glyphs: &[Glyph], bitmaps: &[u8], bpp: u32) -> String {
    let mut s = format!(
        "/* Glyph bitmaps, {bpp} bits per pixel, in glyph table order. */\n\
         static const uint8_t {name}_bitmaps[] = {{\n"
    );
    if bitmaps.is_empty() {
        s.push_str("    0, /* keep the array valid when there is no data */\n");
    }
    for (i, glyph) in glyphs.iter().enumerate() {
        let end = glyphs.get(i + 1).map_or(bitmaps.len(), |next| next.offset);
        s.push_str(&format!("    /* {} ({}x{}) */\n", label(glyph.ch), glyph.width, glyph.height));
        for line in bitmaps[glyph.offset..end].chunks(BITMAP_BYTES_PER_LINE) {
            let cells: Vec<String> = line.iter().map(|byte| format!("0x{byte:02X}")).collect();
            s.push_str(&format!("    {},\n", cells.join(", ")));
        }
    }
    s.push_str("};\n");
    s
}

/// The glyph table with aligned columns: code, bitmap offset, width, height,
/// x offset, y offset, advance.
fn glyph_table(name: &str, glyphs: &[Glyph]) -> Result<String> {
    let codes: Vec<String> = glyphs.iter().map(|g| format!("0x{:04X}U", g.code)).collect();
    let offsets: Vec<String> = glyphs.iter().map(|g| format!("{}U", g.offset)).collect();
    let widths: Vec<String> = glyphs
        .iter()
        .map(|g| to_u8("width", g.ch, g.width as i32).map(|v| v.to_string()))
        .collect::<Result<_>>()?;
    let heights: Vec<String> = glyphs
        .iter()
        .map(|g| to_u8("height", g.ch, g.height as i32).map(|v| v.to_string()))
        .collect::<Result<_>>()?;
    let x_offsets: Vec<String> = glyphs
        .iter()
        .map(|g| to_i8("x offset", g.ch, g.offset_x).map(|v| v.to_string()))
        .collect::<Result<_>>()?;
    let y_offsets: Vec<String> = glyphs
        .iter()
        .map(|g| to_i8("y offset", g.ch, g.offset_y).map(|v| v.to_string()))
        .collect::<Result<_>>()?;
    let advances: Vec<String> = glyphs
        .iter()
        .map(|g| to_u8("advance", g.ch, g.advance).map(|v| v.to_string()))
        .collect::<Result<_>>()?;

    let column = |values: &[String]| values.iter().map(String::len).max().unwrap_or(0);
    let (wc, wo, ww, wh, wx, wy, wa) = (
        column(&codes),
        column(&offsets),
        column(&widths),
        column(&heights),
        column(&x_offsets),
        column(&y_offsets),
        column(&advances),
    );

    let mut s = String::from(
        "/* Glyphs: code, bitmap offset, width, height, x offset, y offset, advance. */\n",
    );
    s.push_str(&format!("static const emb_2d_font_glyph_t {name}_glyphs[] = {{\n"));
    for (i, glyph) in glyphs.iter().enumerate() {
        s.push_str(&format!(
            "    {{ {:>wc$}, {:>wo$}, {:>ww$}, {:>wh$}, {:>wx$}, {:>wy$}, {:>wa$} }}, /* {} */\n",
            codes[i],
            offsets[i],
            widths[i],
            heights[i],
            x_offsets[i],
            y_offsets[i],
            advances[i],
            label(glyph.ch),
        ));
    }
    s.push_str("};\n");
    Ok(s)
}

pub fn run(args: Args) -> Result<()> {
    if !(args.size >= 1.0 && args.size <= 255.0) {
        return fail("--size must be in 1..=255");
    }
    let name = args.name.clone().unwrap_or_else(|| {
        format!("{}_{}", ident_from_path(&args.font), args.size.round() as u32)
    });
    check_ident(&name)?;
    let bpp: u32 = match args.format {
        Format::A1 => 1,
        Format::A2 => 2,
        Format::A4 => 4,
        Format::A8 => 8,
    };

    let font = fontdue::Font::from_bytes(fs::read(&args.font)?, fontdue::FontSettings::default())
        .map_err(|e| format!("{}: {e}", args.font.display()))?;
    let lines = font
        .horizontal_line_metrics(args.size)
        .ok_or("the font has no horizontal line metrics")?;
    let baseline = to_u8("baseline", ' ', lines.ascent.round() as i32)?;
    let line_height = to_u8("line height", ' ', lines.new_line_size.round() as i32)?;

    // Distinct characters, ascending, which is the order the library searches
    let text = fs::read_to_string(&args.chars)?;
    let chars: BTreeSet<char> = text.chars().filter(|c| !matches!(c, '\n' | '\r')).collect();

    let mut glyphs = Vec::new();
    let mut bitmaps: Vec<u8> = Vec::new();
    let mut missing = Vec::new();
    for ch in chars {
        if font.lookup_glyph_index(ch) == 0 && ch != ' ' {
            missing.push(ch);
            continue;
        }
        let (m, coverage) = font.rasterize(ch, args.size);
        let glyph = Glyph {
            ch,
            code: ch as u32,
            offset: bitmaps.len(),
            width: m.width,
            height: m.height,
            offset_x: m.xmin,
            // rows of the bitmap run downwards, so the top is ymin + height above the baseline
            offset_y: m.ymin + m.height as i32,
            advance: m.advance_width.round() as i32,
        };
        bitmaps.extend(pack(&coverage, m.width, m.height, bpp));
        glyphs.push(glyph);
    }
    if !missing.is_empty() {
        let list: String = missing.iter().collect();
        eprintln!("warning: {} character(s) not in the font and skipped: {list}", missing.len());
    }
    if glyphs.is_empty() {
        return fail("no glyph was generated");
    }

    let command = format!(
        "emb2dgen font {} --size {} --name {name}",
        args.font.file_name().and_then(|f| f.to_str()).unwrap_or("?"),
        args.size,
    );
    let mut summary = char_lines(&glyphs, "* Chars:   ", "*          ");
    summary.push(format!("* Bitmaps: {} bytes", bitmaps.len()));
    let path = output_path(&args.output, &name);
    let source = format!(
        "{}\n#include \"emb_2d_font.h\"\n\n{}\n{}\n\
         const emb_2d_font_t {name} = {{\n    .ptGlyphs     = {name}_glyphs,\n    .pchBitmaps   = {name}_bitmaps,\n    \
         .wGlyphCount  = {},\n    .chBpp        = {bpp},\n    .chLineHeight = {line_height},\n    .chBaseline   = {baseline},\n}};\n",
        banner_with(&command, &summary),
        bitmap_array(&name, &glyphs, &bitmaps, bpp),
        glyph_table(&name, &glyphs)?,
        glyphs.len(),
    );
    write_pair(&path, &source, None)?;
    println!(
        "{} glyphs, {} bytes of bitmap, line height {line_height}, baseline {baseline}",
        glyphs.len(),
        bitmaps.len()
    );
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn labels_never_break_a_c_comment() {
        assert_eq!(label(' '), "U+0020 ' '");
        assert_eq!(label('A'), "U+0041 'A'");
        assert_eq!(label('\''), "U+0027");
        assert_eq!(label('*'), "U+002A");
        assert_eq!(label('/'), "U+002F");
        assert_eq!(label('\\'), "U+005C");
        assert_eq!(label('中'), "U+4E2D");
    }

    #[test]
    fn output_groups_bitmaps_by_glyph_and_aligns_glyph_columns() {
        let glyphs = vec![
            Glyph { ch: ' ', code: 0x20, offset: 0, width: 0, height: 0, offset_x: 0, offset_y: 0, advance: 10 },
            Glyph { ch: 'A', code: 0x41, offset: 0, width: 2, height: 1, offset_x: 0, offset_y: 1, advance: 10 },
        ];
        assert_eq!(
            bitmap_array("f", &glyphs, &[0x12, 0x34], 2),
            "/* Glyph bitmaps, 2 bits per pixel, in glyph table order. */\n\
             static const uint8_t f_bitmaps[] = {\n\
             \x20   /* U+0020 ' ' (0x0) */\n\
             \x20   /* U+0041 'A' (2x1) */\n\
             \x20   0x12, 0x34,\n\
             };\n"
        );
        assert_eq!(
            glyph_table("f", &glyphs).unwrap(),
            "/* Glyphs: code, bitmap offset, width, height, x offset, y offset, advance. */\n\
             static const emb_2d_font_glyph_t f_glyphs[] = {\n\
             \x20   { 0x0020U, 0U, 0, 0, 0, 0, 10 }, /* U+0020 ' ' */\n\
             \x20   { 0x0041U, 0U, 2, 1, 0, 1, 10 }, /* U+0041 'A' */\n\
             };\n"
        );
    }

    #[test]
    fn chars_are_written_literally_and_wrapped() {
        let glyph = |ch: char| Glyph {
            ch,
            code: ch as u32,
            offset: 0,
            width: 1,
            height: 1,
            offset_x: 0,
            offset_y: 1,
            advance: 2,
        };
        let glyphs: Vec<Glyph> = [' ', '!', 'a', 'b', 'c'].into_iter().map(glyph).collect();
        assert_eq!(
            char_lines(&glyphs, "* Chars:   ", "*          "),
            ["* Chars:   ' '!abc"]
        );

        // The prefix is 11 columns, so a 75-character set fills 69 on the first line.
        let many: Vec<Glyph> = (0..75).map(|i| glyph((b'a' + (i % 26) as u8) as char)).collect();
        let lines = char_lines(&many, "* Chars:   ", "*          ");
        assert_eq!(lines.len(), 2);
        assert_eq!(lines[0].chars().count(), 80);
        assert_eq!(lines[1].chars().count(), 11 + 6);
        assert!(lines[1].starts_with("*          "));

        // `*/` inside the character list must not end the comment.
        let star_slash: Vec<Glyph> = ['a', '*', '/', 'b'].into_iter().map(glyph).collect();
        assert_eq!(
            char_lines(&star_slash, "* Chars:   ", "*          "),
            ["* Chars:   a*", "*          /b"]
        );
    }

    #[test]
    fn bitmap_lines_wrap_within_a_glyph() {
        let glyphs = vec![
            Glyph { ch: 'A', code: 0x41, offset: 0, width: 2, height: 1, offset_x: 0, offset_y: 1, advance: 10 },
        ];
        let bytes: Vec<u8> = (0..14).collect();
        let text = bitmap_array("f", &glyphs, &bytes, 2);
        assert!(text.contains("    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B,\n    0x0C, 0x0D,\n"));
    }

    #[test]
    fn narrowing_reports_which_glyph_overflowed() {
        assert!(to_u8("advance", 'W', 300).unwrap_err().to_string().contains("U+0057"));
        assert!(to_i8("x offset", 'W', -129).is_err());
        assert_eq!(to_i8("x offset", 'W', -128).unwrap(), -128);
    }
}
