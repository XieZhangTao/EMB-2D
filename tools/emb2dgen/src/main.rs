//! emb2dgen: turns fonts, pictures and the rounded-corner table into C source
//! for EMB_2D. See doc/emb2dgen.md.

mod corner;
mod emit;
mod font;
mod image;

use clap::{Parser, Subcommand};
use std::process::ExitCode;

#[derive(Parser)]
#[command(name = "emb2dgen", version, about = "Resource generator for EMB_2D")]
struct Cli {
    #[command(subcommand)]
    command: Command,
}

#[derive(Subcommand)]
enum Command {
    /// Rounded-corner anti-aliasing cache (emb_2d_mask_rounded_rect_cache.c)
    Corner(corner::Args),
    /// Picture -> coverage mask, indexed color, or true color
    Image(image::Args),
    /// Font file + text file -> glyph coverage bitmaps (a1/a2/a4/a8)
    Font(font::Args),
}

fn main() -> ExitCode {
    let result = match Cli::parse().command {
        Command::Corner(args) => corner::run(args),
        Command::Image(args) => image::run(args),
        Command::Font(args) => font::run(args),
    };
    match result {
        Ok(()) => ExitCode::SUCCESS,
        Err(e) => {
            eprintln!("error: {e}");
            ExitCode::FAILURE
        }
    }
}
