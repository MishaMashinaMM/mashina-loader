// SPDX-License-Identifier: GPL-3.0-only
//! FM1 resident boot menu USB item, measurement-only until recovery is proven.
//! A trusted APP1 image is launched at its normal RAM-app entry, not in an
//! internal flash slot. This is a non-returning handoff, not a flash operation.
use crate::formats::{crc16, le16};
use crate::hw::{Text, sync_cpu};
use crate::text;
pub const STAGE2_ADDRESS: usize = 0x01c3_0000;
pub const STAGE2_MAX: u32 = 0x8000;
unsafe extern "C" { fn ml_usb_stage2() -> u32; }

pub fn sd_probe(_lsb_mhz: u32) -> bool { true }

pub fn sd_stage2(lsb_mhz: u32) -> Option<Text> {
    let n = unsafe { ml_usb_stage2() };
    if n < 16 || n > STAGE2_MAX {
        return Some(text!("USB LOAD ERROR"));
    }
    let image = unsafe { core::slice::from_raw_parts(STAGE2_ADDRESS as *const u8, n as usize) };
    let (body, trailer) = image.split_at(image.len()-8);
    let trailer: &[u8; 8] = trailer.try_into().unwrap();
    // APP1 (FM1, format 1) is distinct from historical STG2 fixtures.
    // CRC is not authentication. Only use the trusted project LOADER.BIN.
    if trailer[..4] != *b"APP1" || le16(trailer,4) != crc16(0,body)
        || trailer[6..] != [1,1] {
        return Some(text!("BAD LOADER.BIN"));
    }
    sync_cpu();
    unsafe { core::mem::transmute::<usize, extern "C" fn(u32)>(STAGE2_ADDRESS)(lsb_mhz) };
    None
}
