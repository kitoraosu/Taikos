use rosu_pp::Beatmap;
use rosu_pp::taiko::TaikoPerformance;
use std::slice;

#[no_mangle]
pub extern "C" fn rosu_beatmap_from_bytes(bytes: *const u8, len: usize) -> *mut Beatmap {
    if bytes.is_null() || len == 0 {
        return std::ptr::null_mut();
    }
    let slice = unsafe { slice::from_raw_parts(bytes, len) };
    match Beatmap::from_bytes(slice) {
        Ok(bm) => Box::into_raw(Box::new(bm)),
        Err(_) => std::ptr::null_mut(),
    }
}

#[no_mangle]
pub extern "C" fn rosu_beatmap_free(bm_ptr: *mut Beatmap) {
    if !bm_ptr.is_null() {
        unsafe { drop(Box::from_raw(bm_ptr)); }
    }
}

#[no_mangle]
pub extern "C" fn rosu_beatmap_taiko_stars(bm_ptr: *const Beatmap) -> f64 {
    rosu_beatmap_taiko_stars_with_mods(bm_ptr, 0)
}

#[no_mangle]
pub extern "C" fn rosu_beatmap_taiko_stars_with_mods(bm_ptr: *const Beatmap, mods: u32) -> f64 {
    if bm_ptr.is_null() {
        return 0.0;
    }
    let bm = unsafe { &*bm_ptr };
    let mut perf = TaikoPerformance::new(bm);
    if mods != 0 {
        perf = perf.mods(mods);
    }
    match perf.calculate() {
        Ok(attrs) => attrs.stars(),
        Err(_) => 0.0,
    }
}

#[no_mangle]
pub extern "C" fn rosu_beatmap_taiko_pp(
    bm_ptr: *const Beatmap,
    combo: u32,
    n300: u32,
    n100: u32,
    n_misses: u32,
) -> f64 {
    rosu_beatmap_taiko_pp_with_mods(bm_ptr, combo, n300, n100, n_misses, 0)
}

#[no_mangle]
pub extern "C" fn rosu_beatmap_taiko_pp_with_mods(
    bm_ptr: *const Beatmap,
    combo: u32,
    n300: u32,
    n100: u32,
    n_misses: u32,
    mods: u32,
) -> f64 {
    if bm_ptr.is_null() {
        return 0.0;
    }
    let bm = unsafe { &*bm_ptr };
    let mut perf = TaikoPerformance::new(bm);
    perf = perf.combo(combo).n300(n300).n100(n100).misses(n_misses);
    if mods != 0 {
        perf = perf.mods(mods);
    }
    match perf.calculate() {
        Ok(attrs) => attrs.pp(),
        Err(_) => 0.0,
    }
}

#[no_mangle]
pub extern "C" fn rosu_calculate_taiko_stars_from_bytes(bytes: *const u8, len: usize) -> f64 {
    if bytes.is_null() || len == 0 {
        return 0.0;
    }
    let slice = unsafe { slice::from_raw_parts(bytes, len) };
    if let Ok(bm) = Beatmap::from_bytes(slice) {
        match TaikoPerformance::new(&bm).calculate() {
            Ok(attrs) => attrs.stars(),
            Err(_) => 0.0,
        }
    } else {
        0.0
    }
}
