//! End to end: generate every image format, compile the generated C against the
//! real EMB_2D sources with gcc, read the data back through the library and
//! compare it with values computed here, independently of the generator.
//! Skipped when gcc is not on the PATH.

use std::fs;
use std::path::{Path, PathBuf};
use std::process::Command;

const W: u32 = 11;
const H: u32 = 7;

fn pixel(x: u32, y: u32) -> [u8; 4] {
    let d = (((x as f64 - 5.0).powi(2) + (y as f64 - 3.0).powi(2))).sqrt();
    let a = ((3.6 - d) * 255.0).clamp(0.0, 255.0) as u8;
    match (x, y) {
        (0, 0) => [10, 20, 30, 0],          // transparent
        (10, 6) => [255, 0, 255, 255],      // opaque, equal to the default color key
        _ => [(x * 25) as u8, (y * 40) as u8, (200 - x * 10) as u8, a],
    }
}

fn root() -> PathBuf {
    Path::new(env!("CARGO_MANIFEST_DIR")).join("../..")
}

fn gcc_available() -> bool {
    Command::new("gcc").arg("--version").output().is_ok()
}

fn generate(dir: &Path, args: &[&str]) {
    let out = Command::new(env!("CARGO_BIN_EXE_emb2dgen")).args(args).current_dir(dir).output().unwrap();
    assert!(out.status.success(), "{}", String::from_utf8_lossy(&out.stderr));
}

/// Compile `harness` with the generated `name.c` and return what it prints
fn run_harness(dir: &Path, harness: &str, name: &str) -> String {
    let main_c = dir.join(format!("h_{name}.c"));
    fs::write(&main_c, harness.replace("NAME", name)).unwrap();
    let exe = dir.join(format!("h_{name}.exe"));
    let r = root();
    let mut cmd = Command::new("gcc");
    // The expected pixel values use exact RGB565 blending.
    cmd.args(["-std=c11", "-O1", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function", "-D__NOP()=((void)0)",
              "-DEMB_2D_RGB565_BLEND_FAST=0"]);
    for sub in ["src", "src/core", "src/image", "src/mask", "src/utility", "src/widget"] {
        cmd.arg(format!("-I{}", r.join(sub).display()));
    }
    cmd.arg(format!("-I{}", dir.display()));
    cmd.arg(&main_c).arg(dir.join(format!("{name}.c"))).arg(r.join("src/mask/emb_2d_mask.c")).arg(r.join("src/mask/emb_2d_mask_bitmap.c"));
    if harness == INDEXED_HARNESS || harness == MASK_HARNESS {
        for source in ["src/draw/emb_2d_draw_image.c", "src/draw/emb_2d_draw_mask.c", "src/core/emb_2d_region.c"] {
            cmd.arg(r.join(source));
        }
    }
    cmd.arg("-o").arg(&exe);
    let built = cmd.output().unwrap();
    assert!(built.status.success(), "{}", String::from_utf8_lossy(&built.stderr));
    let rendered = Command::new(&exe).output().unwrap();
    assert!(rendered.status.success(), "{}", String::from_utf8_lossy(&rendered.stderr));
    String::from_utf8(rendered.stdout).unwrap()
}

const MASK_HARNESS: &str = r#"
#include <stdio.h>
#include "draw/emb_2d_draw_image.h"
#include "emb_2d_mask_bitmap.h"
#include "NAME.h"
int main(void) {
    emb_2d_mask_shape_t s; emb_2d_location_t at = {-3, 5};
    emb_2d_mask_bitmap_t b = {NAME.pvData, NAME.tSize, (uint8_t)NAME.chFormat};
    if (NAME.chFormat > EMB_2D_IMAGE_A8) return 1;
    emb_2d_mask_bitmap_init(&s, &b, at);
    uint8_t coverage[11];
    if ((size_t)NAME.tSize.iWidth > sizeof coverage) return 1;
    for (int y = 0; y < NAME.tSize.iHeight; y++) {
        emb_2d_mask_shape_get_row_coverage(&s, at.iX, (emb_2d_value_t)(at.iY + y),
                                          (uint16_t)NAME.tSize.iWidth, coverage);
        for (int x = 0; x < NAME.tSize.iWidth; x++)
            printf("%d ", coverage[x]);
    }

    emb_2d_color_t pixels[9 * 5] = {0};
    emb_2d_surface_t surface = {.ptBuffer = pixels, .tBounds = {{-2, 6}, {9, 5}}, .hwStride = 9};
    const emb_2d_draw_image_dsc_t draw = {.tColor = 0xffff, .chOpacity = 255};
    emb_2d_draw_image(&surface, &NAME, at, &draw);
    for (int i = 0; i < 9 * 5; i++) printf("%u ", (unsigned)pixels[i]);
    return 0;
}"#;

const COLOR_HARNESS: &str = r#"
#include <stdio.h>
#include "NAME.h"
int main(void) {
    int n = NAME.tSize.iWidth * NAME.tSize.iHeight;
    printf("%d %u ", (int)NAME.chFormat, (unsigned)NAME.wColorKey);
    for (int i = 0; i < n; i++) switch (NAME.chFormat) {
        case EMB_2D_IMAGE_RGB565: case EMB_2D_IMAGE_RGB565_KEY: printf("%u ", ((const uint16_t *)NAME.pvData)[i]); break;
        case EMB_2D_IMAGE_RGB888: for (int c = 0; c < 3; c++) printf("%u ", ((const uint8_t *)NAME.pvData)[3 * i + c]); break;
        case EMB_2D_IMAGE_ARGB8888: printf("%u ", ((const uint32_t *)NAME.pvData)[i]); break;
        default: return 1;
    }
    return 0;
}"#;

const INDEXED_HARNESS: &str = r#"
#include <stdio.h>
#include "draw/emb_2d_draw_image.h"
#include "NAME.h"
int main(void) {
    enum { WIDTH = 256, STRIDE = WIDTH + 2 };
    static uint8_t coverage[257];
    emb_2d_color_t pixels[STRIDE * 2];
    for (int i = 0; i < 257; i++) coverage[i] = (uint8_t)(i * 3);
    const emb_2d_image_dsc_t mask = {.pvData = coverage, .tSize = {257, 1}, .chFormat = EMB_2D_IMAGE_A8};
    const emb_2d_draw_image_dsc_t plain = {.chOpacity = 255};
    const emb_2d_draw_image_dsc_t masked = {.ptMask = &mask, .chOpacity = 149};
    emb_2d_surface_t surface = {.ptBuffer = pixels, .tBounds = {{0, 0}, {WIDTH, 2}}, .hwStride = STRIDE};
    emb_2d_image_dsc_t short_palette = NAME;
    short_palette.hwPaletteCount = 1;
    printf("%u ", (unsigned)NAME.hwPaletteCount);
    for (int pass = 0; pass < 3; pass++) {
        for (int i = 0; i < STRIDE * 2; i++) pixels[i] = 0x2965;
        emb_2d_draw_image(&surface, pass == 2 ? &short_palette : &NAME,
                          (emb_2d_location_t){-1, 0}, pass == 1 ? &masked : &plain);
        for (int i = 0; i < STRIDE * 2; i++) printf("%u ", (unsigned)pixels[i]);
    }
    return 0;
}"#;

fn numbers(text: &str) -> Vec<u32> {
    text.split_whitespace().map(|t| t.parse().unwrap()).collect()
}

fn rgb565(c: [u32; 3]) -> u32 {
    (((c[0] * 31 + 127) / 255) << 11) | (((c[1] * 63 + 127) / 255) << 5) | ((c[2] * 31 + 127) / 255)
}

fn over(p: [u8; 4], bg: [u32; 3]) -> [u32; 3] {
    let a = p[3] as u32;
    [0, 1, 2].map(|i| (p[i] as u32 * a + bg[i] * (255 - a) + 127) / 255)
}

#[test]
fn indexed_images_draw_all_palette_sizes_with_clipping_and_alpha() {
    if !gcc_available() {
        eprintln!("gcc not found: skipped");
        return;
    }
    let dir = std::env::temp_dir().join(format!("emb2dgen_indexed_{}", std::process::id()));
    fs::create_dir_all(&dir).unwrap();
    let alpha_mul = |a: u32, b: u32| (a * b + 127) / 255;
    let background = 0x2965u32;
    let rgb = |p: [u8; 4]| [u32::from(p[0] >> 3), u32::from(p[1] >> 2), u32::from(p[2] >> 3)];
    let blend = |p, a| {
        let src = rgb(p);
        let dst = [(background >> 11) & 31, (background >> 5) & 63, background & 31];
        let [r, g, b] = [0, 1, 2].map(|i| (src[i] * a + dst[i] * (255 - a) + 127) / 255);
        (r << 11) | (g << 5) | b
    };

    for bpp in [1, 2, 4, 8] {
        let count = 1u32 << bpp;
        let pixel = |x: u32, y: u32| {
            let index = ((x + y * 9) % count) as u8;
            [index, 255, index.wrapping_mul(53), (u32::from(index) * 255 / (count - 1)) as u8]
        };
        let image = image::RgbaImage::from_fn(257, 2, |x, y| image::Rgba(pixel(x, y)));
        image.save(dir.join("indexed.png")).unwrap();
        let name = format!("indexed_{bpp}");
        generate(&dir, &["image", "indexed.png", "-f", &format!("index{bpp}"), "-n", &name]);
        let got = numbers(&run_harness(&dir, INDEXED_HARNESS, &name));

        let mut want = vec![count];
        for pass in 0..3 {
            for y in 0..2 {
                for x in 0..258 {
                    if x >= 256 || pass == 2 {
                        want.push(background);
                        continue;
                    }
                    let source_x = x + 1;
                    let p = pixel(source_x, y);
                    let mut alpha = u32::from(p[3]);
                    if pass == 1 {
                        let coverage = if y == 0 { (source_x * 3) & 255 } else { 0 };
                        alpha = alpha_mul(alpha_mul(alpha, 149), coverage);
                    }
                    want.push(blend(p, alpha));
                }
            }
        }
        assert_eq!(got, want, "index{bpp}");
    }
    fs::remove_dir_all(dir).unwrap();
}

#[test]
fn every_image_format_reads_back_through_the_library() {
    if !gcc_available() {
        eprintln!("gcc not found: skipped");
        return;
    }
    let dir = std::env::temp_dir().join("emb2dgen_e2e");
    let _ = fs::remove_dir_all(&dir);
    fs::create_dir_all(&dir).unwrap();

    let mut picture = image::RgbaImage::new(W, H);
    for y in 0..H {
        for x in 0..W {
            picture.put_pixel(x, y, image::Rgba(pixel(x, y)));
        }
    }
    picture.save(dir.join("dot.png")).unwrap();
    let pixels: Vec<[u8; 4]> = (0..H).flat_map(|y| (0..W).map(move |x| pixel(x, y))).collect();

    // coverage masks: alpha -> n bits -> back to A8
    for (bpp, scale) in [(1u32, 255u32), (2, 85), (4, 17), (8, 1)] {
        let name = format!("dot_a{bpp}");
        generate(&dir, &["image", "dot.png", "-f", &format!("a{bpp}"), "-n", &name]);
        let max = (1 << bpp) - 1;
        let want: Vec<u32> = pixels.iter().map(|p| (p[3] as u32 * max + 127) / 255 * scale).collect();
        let got = numbers(&run_harness(&dir, MASK_HARNESS, &name));
        assert_eq!(got[..want.len()], want, "a{bpp} row coverage");
        let drawn: Vec<u32> = want.chunks_exact(W as usize).skip(1).take(H as usize - 2)
            .flat_map(|row| row[1..row.len() - 1].iter().map(|&alpha| rgb565([alpha; 3])))
            .collect();
        assert_eq!(got[want.len()..], drawn, "a{bpp} clipped drawing");
    }

    // true color: format, key, then the pixels
    let black = [0, 0, 0];
    generate(&dir, &["image", "dot.png", "-f", "rgb565", "-n", "c565"]);
    let want: Vec<u32> = pixels.iter().map(|p| rgb565(over(*p, black))).collect();
    assert_eq!(numbers(&run_harness(&dir, COLOR_HARNESS, "c565"))[2..], want[..], "rgb565");

    generate(&dir, &["image", "dot.png", "-f", "rgb565", "-n", "c565s", "--swap"]);
    let want: Vec<u32> = want.iter().map(|w| ((w & 0xFF) << 8) | (w >> 8)).collect();
    assert_eq!(numbers(&run_harness(&dir, COLOR_HARNESS, "c565s"))[2..], want[..], "rgb565 --swap");

    let key = rgb565([255, 0, 255]);
    generate(&dir, &["image", "dot.png", "-f", "rgb565-key", "-n", "ckey"]);
    let got = numbers(&run_harness(&dir, COLOR_HARNESS, "ckey"));
    let want: Vec<u32> = pixels
        .iter()
        .map(|p| {
            let c = rgb565(over(*p, black));
            if p[3] < 128 { key } else if c == key { c ^ 1 } else { c }
        })
        .collect();
    assert_eq!(got[..2], [0x21, key], "format (EMB_2D_IMAGE_RGB565_KEY) and key");
    assert_eq!(got[2..], want[..], "rgb565-key");
    assert_eq!(want[0], key, "a transparent pixel is the key");
    assert_ne!(*want.last().unwrap(), key, "an opaque pixel equal to the key is nudged off it");

    generate(&dir, &["image", "dot.png", "-f", "rgb888", "-n", "c888"]);
    let want: Vec<u32> = pixels.iter().flat_map(|p| over(*p, black)).collect();
    assert_eq!(numbers(&run_harness(&dir, COLOR_HARNESS, "c888"))[2..], want[..], "rgb888");

    generate(&dir, &["image", "dot.png", "-f", "argb8888", "-n", "c8888"]);
    let want: Vec<u32> = pixels
        .iter()
        .map(|p| (p[3] as u32) << 24 | (p[0] as u32) << 16 | (p[1] as u32) << 8 | p[2] as u32)
        .collect();
    assert_eq!(numbers(&run_harness(&dir, COLOR_HARNESS, "c8888"))[2..], want[..], "argb8888");
}

#[test]
fn bad_input_fails_with_a_message_and_writes_nothing() {
    let dir = std::env::temp_dir().join("emb2dgen_bad");
    let _ = fs::remove_dir_all(&dir);
    fs::create_dir_all(&dir).unwrap();
    let run = |args: &[&str]| Command::new(env!("CARGO_BIN_EXE_emb2dgen")).args(args).current_dir(&dir).output().unwrap();

    let out = run(&["image", "missing.png", "-f", "a4"]);
    assert!(!out.status.success());
    let out = run(&["image", "missing.png", "-f", "a4", "-n", "bad-name"]);
    assert!(String::from_utf8_lossy(&out.stderr).contains("not a valid C identifier"));
    let out = run(&["font", "missing.ttf", "missing.txt", "--size", "300", "-f", "a4"]);
    assert!(String::from_utf8_lossy(&out.stderr).contains("--size"));
    assert_eq!(fs::read_dir(&dir).unwrap().count(), 0, "nothing was written");
}
