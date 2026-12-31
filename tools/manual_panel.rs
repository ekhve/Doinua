// SPDX-License-Identifier: GPL-3.0-only
// Use the pinned emulator's own drawing and hit boxes. No display or device needed.
#[allow(dead_code)]
#[path = "../third_party/fm1-emu/crates/fm1-live/src/panel.rs"]
mod panel;
use std::io::{self, Write};

fn main() {
    // Host matrix order: 14 buttons then F3 through G5. Scale logical LED
    // levels to the fractions of a scan used by fm1-live.
    let mut args = std::env::args().skip(1);
    // KIT_LIGHT_* are modes, not consecutive intensity values. Show a
    // breathing LED partway up so it remains visible in a still picture.
    let leds = std::array::from_fn(|_| match args.next().unwrap().as_str() {
        "0" => 0.0, "1" => 0.004, "2" => 0.08, "3" => 0.04, "4" => 0.012,
        _ => panic!("unknown host LED mode"),
    });
    let down = std::array::from_fn(|_| args.next().unwrap() == "1");
    let turns: [i32; 7] = std::array::from_fn(|_| args.next().unwrap().parse().unwrap());
    let clicks = panel::ENCS.map(|(_, i, ..)| turns[i as usize]);
    let state = panel::State {
        lcd: &[0; 240 * 240], enc_clicks: &clicks, pot: 512,
        down: &down, leds: &leds, turning: &[0; 8],
    };
    let mut pixels = vec![0; panel::W * panel::H];
    panel::draw(&mut pixels, &panel::base(), &state);
    println!("{} {} {} {}", panel::W, panel::H, panel::LCD_X, panel::LCD_Y);
    for (_, id, x, y, r) in panel::ENCS {
        println!("enc{id} {x} {y} {r}");
    }
    for (name, _, x, y, w, h) in panel::buttons() {
        println!("{name} {x} {y} {w} {h}");
    }
    for (id, x, y, w, h, _) in panel::keys() {
        println!("key{} {x} {y} {w} {h}", id - 14);
    }
    println!();
    let rgb: Vec<u8> = pixels.into_iter().flat_map(|p| [(p >> 16) as u8, (p >> 8) as u8, p as u8]).collect();
    io::stdout().write_all(&rgb).unwrap();
}
