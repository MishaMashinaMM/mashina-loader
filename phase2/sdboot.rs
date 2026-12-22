// SPDX-License-Identifier: GPL-3.0-only
//! FM1 size experiment: proposed replacement for m-bootloader's SD module.
//! The executable is not distributed or authorized for flashing.
use crate::formats::{crc16, le16};
use crate::hw::{Text, sync_cpu};
use crate::text;
pub const STAGE2_ADDRESS: usize = 0x01c2_8000;
pub const STAGE2_MAX: u32 = 0x8000;

unsafe extern "C" { fn ml_usb_stage2() -> u32; }

// Offer the USB entry unconditionally; do not start the host before selection.
pub fn sd_probe(_lsb_mhz: u32) -> bool { true }

pub fn sd_stage2(lsb_mhz: u32) -> Option<Text> {
    let n = unsafe { ml_usb_stage2() };
    if n <= 8 || n > STAGE2_MAX {
        return Some(text!("USB LOAD ERROR"));
    }
    let image = unsafe { core::slice::from_raw_parts(STAGE2_ADDRESS as *const u8, n as usize) };
    let (body, trailer) = image.split_at(image.len()-8);
    let trailer: &[u8; 8] = trailer.try_into().unwrap();
    // Proposed FM1 stage ABI: STG2, CRC16, board 1, ABI 1.
    // This detects corruption; it is NOT authentication.
    if trailer[..4] != *b"STG2" || le16(trailer,4) != crc16(0,body)
        || trailer[6..] != [1,1] {
        return Some(text!("BAD LOADER.BIN"));
    }
    sync_cpu();
    // Included to measure the entire proposed path, not a stub.
    unsafe { core::mem::transmute::<usize, extern "C" fn(u32)>(STAGE2_ADDRESS)(lsb_mhz) };
    None
}
