use std::fs::File;
use std::io::Write;

fn dist_segment(px: f64, py: f64, ax: f64, ay: f64, bx: f64, by: f64) -> f64 {
    let vx = bx - ax;
    let vy = by - ay;
    let wx = px - ax;
    let wy = py - ay;
    let len_sq = vx * vx + vy * vy;
    let t = if len_sq > 0.0 {
        ((wx * vx + wy * vy) / len_sq).clamp(0.0, 1.0)
    } else {
        0.0
    };
    let dx = px - (ax + t * vx);
    let dy = py - (ay + t * vy);
    (dx * dx + dy * dy).sqrt()
}

fn sd_rounded_box(px: f64, py: f64, bx: f64, by: f64, r: f64) -> f64 {
    let qx = px.abs() - bx + r;
    let qy = py.abs() - by + r;
    let out_x = qx.max(0.0);
    let out_y = qy.max(0.0);
    (out_x * out_x + out_y * out_y).sqrt() + qx.max(qy).min(0.0) - r
}

fn blend_over(dst: [f64; 4], src: [f64; 4]) -> [f64; 4] {
    let sa = src[3];
    let da = dst[3];
    let out_a = sa + da * (1.0 - sa);
    if out_a <= 1e-6 {
        return [0.0, 0.0, 0.0, 0.0];
    }
    [
        (src[0] * sa + dst[0] * da * (1.0 - sa)) / out_a,
        (src[1] * sa + dst[1] * da * (1.0 - sa)) / out_a,
        (src[2] * sa + dst[2] * da * (1.0 - sa)) / out_a,
        out_a,
    ]
}

fn smoothstep(edge0: f64, edge1: f64, x: f64) -> f64 {
    let t = ((x - edge0) / (edge1 - edge0)).clamp(0.0, 1.0);
    t * t * (3.0 - 2.0 * t)
}

fn rgb(hex: u32, a: f64) -> [f64; 4] {
    [
        ((hex >> 16) & 0xFF) as f64 / 255.0,
        ((hex >> 8) & 0xFF) as f64 / 255.0,
        (hex & 0xFF) as f64 / 255.0,
        a.clamp(0.0, 1.0),
    ]
}

fn sample_logo_pixel(nx: f64, ny: f64, px_size: f64) -> [f64; 4] {
    let aa = (1.6 / px_size).max(0.012);

    // 1. Dark slate squircle badge with crisp border rim
    let sd_box = sd_rounded_box(nx, ny, 0.88, 0.88, 0.24);
    if sd_box > aa {
        return [0.0, 0.0, 0.0, 0.0];
    }
    let badge_alpha = 1.0 - smoothstep(-aa, aa, sd_box);
    let rim_width = (0.075f64).max(1.2 / px_size);
    let is_rim = smoothstep(-rim_width - aa, -rim_width + aa, sd_box);

    // Uniform flat dark slate interior (#11161F) for clean edges & compact PNG compression
    let bg_r = 0x11 as f64 / 255.0;
    let bg_g = 0x16 as f64 / 255.0;
    let bg_b = 0x1F as f64 / 255.0;

    let rim_col = rgb(0x475569, 1.0);
    let mut col = [
        bg_r * (1.0 - is_rim) + rim_col[0] * is_rim,
        bg_g * (1.0 - is_rim) + rim_col[1] * is_rim,
        bg_b * (1.0 - is_rim) + rim_col[2] * is_rim,
        badge_alpha,
    ];

    // 2. Crisp off-white geometric watchdog shield frame
    let shield_pts = [
        (0.0, -0.58),
        (0.56, -0.34),
        (0.52, 0.16),
        (0.0, 0.62),
        (-0.52, 0.16),
        (-0.56, -0.34),
    ];
    let mut d_shield = f64::MAX;
    for i in 0..shield_pts.len() {
        let a = shield_pts[i];
        let b = shield_pts[(i + 1) % shield_pts.len()];
        d_shield = d_shield.min(dist_segment(nx, ny, a.0, a.1, b.0, b.1));
    }
    let shield_hw = (0.055f64).max(1.05 / px_size);
    if d_shield < shield_hw + aa {
        let a = (1.0 - smoothstep(shield_hw - aa, shield_hw + aa, d_shield)) * badge_alpha;
        col = blend_over(col, rgb(0xF8FAFC, a));
    }

    // 3. Sharp resource heartbeat pulse waveform across shield interior
    let pulse_pts = [
        (-0.42, 0.02),
        (-0.20, 0.02),
        (-0.08, -0.28),
        (0.07, 0.28),
        (0.20, -0.14),
        (0.28, 0.02),
        (0.42, 0.02),
    ];
    let mut d_pulse = f64::MAX;
    for i in 0..(pulse_pts.len() - 1) {
        let a = pulse_pts[i];
        let b = pulse_pts[i + 1];
        d_pulse = d_pulse.min(dist_segment(nx, ny, a.0, a.1, b.0, b.1));
    }
    let pulse_hw = (0.052f64).max(1.0 / px_size);
    if d_pulse < pulse_hw + aa {
        let a = (1.0 - smoothstep(pulse_hw - aa, pulse_hw + aa, d_pulse)) * badge_alpha;
        col = blend_over(col, rgb(0x38BDF8, a));
    }

    // 4. Red watchdog alert pip at top-right badge corner with dark separation ring
    let px = 0.56;
    let py = -0.56;
    let d_pip = ((nx - px) * (nx - px) + (ny - py) * (ny - py)).sqrt();
    let pip_r = (0.125f64).max(1.5 / px_size);
    let pip_cut = pip_r + (0.05f64).max(0.8 / px_size);
    if d_pip < pip_cut + aa {
        let cut_a = (1.0 - smoothstep(pip_cut - aa, pip_cut + aa, d_pip)) * badge_alpha;
        col = blend_over(col, rgb(0x11161F, cut_a));
    }
    if d_pip < pip_r + aa {
        let pip_a = (1.0 - smoothstep(pip_r - aa, pip_r + aa, d_pip)) * badge_alpha;
        col = blend_over(col, rgb(0xEF4444, pip_a));
    }

    col
}

fn render_dib_entry(size: usize) -> Vec<u8> {
    let mut buf = Vec::new();
    let header_len: u32 = 40;
    let and_stride = ((size + 31) / 32) * 4;
    let xor_size = size * size * 4;
    let and_size = and_stride * size;
    let total_image_bytes = header_len + (xor_size + and_size) as u32;

    // BITMAPINFOHEADER (biHeight = 2 * size for XOR + AND masks)
    buf.extend_from_slice(&40u32.to_le_bytes());
    buf.extend_from_slice(&(size as i32).to_le_bytes());
    buf.extend_from_slice(&((size * 2) as i32).to_le_bytes());
    buf.extend_from_slice(&1u16.to_le_bytes()); // biPlanes
    buf.extend_from_slice(&32u16.to_le_bytes()); // biBitCount
    buf.extend_from_slice(&0u32.to_le_bytes()); // BI_RGB
    buf.extend_from_slice(&(total_image_bytes - header_len).to_le_bytes());
    buf.extend_from_slice(&0i32.to_le_bytes());
    buf.extend_from_slice(&0i32.to_le_bytes());
    buf.extend_from_slice(&0u32.to_le_bytes());
    buf.extend_from_slice(&0u32.to_le_bytes());

    let mut alphas = vec![0u8; size * size];
    // XOR mask: bottom-up rows
    for row_bottom in 0..size {
        let py = size - 1 - row_bottom;
        for px in 0..size {
            let mut acc = [0.0f64; 4];
            for sy in 0..4 {
                for sx in 0..4 {
                    let u = (px as f64 + (sx as f64 + 0.5) / 4.0) / (size as f64);
                    let v = (py as f64 + (sy as f64 + 0.5) / 4.0) / (size as f64);
                    let s = sample_logo_pixel(2.0 * u - 1.0, 2.0 * v - 1.0, size as f64);
                    let w = s[3];
                    acc[0] += s[0] * w;
                    acc[1] += s[1] * w;
                    acc[2] += s[2] * w;
                    acc[3] += w;
                }
            }
            let a_norm = (acc[3] / 16.0).clamp(0.0, 1.0);
            let (r, g, b) = if acc[3] > 1e-6 {
                (
                    (acc[0] / acc[3]).clamp(0.0, 1.0),
                    (acc[1] / acc[3]).clamp(0.0, 1.0),
                    (acc[2] / acc[3]).clamp(0.0, 1.0),
                )
            } else {
                (0.0, 0.0, 0.0)
            };
            let a_u8 = (a_norm * 255.0).round() as u8;
            alphas[py * size + px] = a_u8;
            buf.push((b * 255.0).round() as u8);
            buf.push((g * 255.0).round() as u8);
            buf.push((r * 255.0).round() as u8);
            buf.push(a_u8);
        }
    }

    // AND mask: bottom-up rows, 1-bpp, DWORD-aligned stride
    for row_bottom in 0..size {
        let py = size - 1 - row_bottom;
        let mut row_bytes = vec![0u8; and_stride];
        for px in 0..size {
            if alphas[py * size + px] < 16 {
                row_bytes[px / 8] |= 1 << (7 - (px % 8));
            }
        }
        buf.extend_from_slice(&row_bytes);
    }

    buf
}

fn main() {
    let out_path = std::env::args()
        .nth(1)
        .unwrap_or_else(|| "agent_watchdog.ico".to_string());
    let sizes = [16usize, 24, 32, 48, 64, 256];
    let images: Vec<Vec<u8>> = sizes.iter().map(|&s| render_dib_entry(s)).collect();

    let mut ico = Vec::new();
    // ICONDIR
    ico.extend_from_slice(&0u16.to_le_bytes());
    ico.extend_from_slice(&1u16.to_le_bytes());
    ico.extend_from_slice(&(sizes.len() as u16).to_le_bytes());

    let mut offset = 6u32 + 16u32 * (sizes.len() as u32);
    for (&s, img) in sizes.iter().zip(images.iter()) {
        let dim = if s >= 256 { 0u8 } else { s as u8 };
        ico.push(dim); // bWidth
        ico.push(dim); // bHeight
        ico.push(0);   // bColorCount
        ico.push(0);   // bReserved
        ico.extend_from_slice(&1u16.to_le_bytes());  // wPlanes
        ico.extend_from_slice(&32u16.to_le_bytes()); // wBitCount
        ico.extend_from_slice(&(img.len() as u32).to_le_bytes());
        ico.extend_from_slice(&offset.to_le_bytes());
        offset += img.len() as u32;
    }

    for img in &images {
        ico.extend_from_slice(img);
    }

    let mut f = File::create(&out_path).expect("create ico");
    f.write_all(&ico).expect("write ico");
    println!("Generated {} ({} bytes, {} sizes)", out_path, ico.len(), sizes.len());
}
