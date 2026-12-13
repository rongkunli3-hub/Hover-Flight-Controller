#!/usr/bin/env python3
"""
把线稿图转成"深色模式发光线条"PNG：
  - 解码 PNG（RGB8，非隔行）
  - 面积平均缩放到目标宽度
  - 白色背景 -> 全透明；黑线 -> 亮色（可指定 RGB）
  - RGBA 重新编码（zlib），体积可控

纯标准库实现，不依赖 PIL。
用法: python tools/lineart_dark.py web/gamepad_base.png web/gamepad_dark.png 1000 224 232 240
"""
import sys, zlib, struct

LINE_RGB = (228, 236, 246)   # 默认线条亮色（冷白）

def paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    return b if pb <= pc else c

def decode_png(data):
    assert data[:8] == b'\x89PNG\r\n\x1a\n', 'not png'
    pos = 8
    width = height = bit = ctype = None
    idat = bytearray()
    interlace = 0
    while pos < len(data):
        ln = struct.unpack('>I', data[pos:pos+4])[0]
        typ = data[pos+4:pos+8]
        chunk = data[pos+8:pos+8+ln]
        pos += 12 + ln
        if typ == b'IHDR':
            width, height, bit, ctype, _, _, interlace = struct.unpack('>IIBBBBB', chunk)
        elif typ == b'IDAT':
            idat += chunk
        elif typ == b'IEND':
            break
    assert bit == 8 and ctype == 2 and interlace == 0, f'unsupported bit={bit} ctype={ctype} interlace={interlace}'
    raw = zlib.decompress(bytes(idat))
    bpp = 3
    stride = width * bpp
    out = bytearray(width * height * bpp)
    prev = bytearray(stride)
    p = 0
    for y in range(height):
        ft = raw[p]; p += 1
        line = bytearray(raw[p:p+stride]); p += stride
        if ft == 0:
            pass
        elif ft == 1:
            for i in range(bpp, stride):
                line[i] = (line[i] + line[i-bpp]) & 0xFF
        elif ft == 2:
            for i in range(stride):
                line[i] = (line[i] + prev[i]) & 0xFF
        elif ft == 3:
            for i in range(stride):
                a = line[i-bpp] if i >= bpp else 0
                line[i] = (line[i] + ((a + prev[i]) >> 1)) & 0xFF
        elif ft == 4:
            for i in range(stride):
                a = line[i-bpp] if i >= bpp else 0
                c = prev[i-bpp] if i >= bpp else 0
                line[i] = (line[i] + paeth(a, prev[i], c)) & 0xFF
        else:
            raise ValueError('bad filter %d' % ft)
        out[y*stride:(y+1)*stride] = line
        prev = line
    return width, height, out

def box_resize(w, h, buf, dw, dh):
    """面积平均缩放（RGB）"""
    out = bytearray(dw * dh * 3)
    xr = w / dw
    yr = h / dh
    for dy in range(dh):
        y0 = int(dy * yr); y1 = max(y0+1, int((dy+1) * yr))
        if y1 > h: y1 = h
        for dx in range(dw):
            x0 = int(dx * xr); x1 = max(x0+1, int((dx+1) * xr))
            if x1 > w: x1 = w
            r = g = b = 0
            n = 0
            for yy in range(y0, y1):
                base = yy * w * 3
                for xx in range(x0, x1):
                    i = base + xx * 3
                    r += buf[i]; g += buf[i+1]; b += buf[i+2]
                    n += 1
            o = (dy * dw + dx) * 3
            out[o] = r // n; out[o+1] = g // n; out[o+2] = b // n
    return out

def to_dark_rgba(w, h, rgb, line_rgb, soft=1.0):
    """白底->透明，黑线->亮色。alpha = 255 - 亮度（带一点对比拉伸）"""
    lr, lg, lb = line_rgb
    out = bytearray(w * h * 4)
    for i in range(w * h):
        r = rgb[i*3]; g = rgb[i*3+1]; b = rgb[i*3+2]
        lum = (r*299 + g*587 + b*114) // 1000          # 0..255
        # 背景亮度约 250+，线条约 0..80；用对比拉伸让线条更实、背景全透明
        a = 255 - lum
        if a < 24:                                        # 近白一律透明
            a = 0
        elif a > 235:
            a = 255
        else:
            a = int((a - 24) * 255 / (235 - 24) * soft)
            a = max(0, min(255, a))
        o = i * 4
        out[o] = lr; out[o+1] = lg; out[o+2] = lb; out[o+3] = a
    return out

def encode_png(w, h, rgba):
    raw = bytearray()
    stride = w * 4
    for y in range(h):
        raw.append(0)
        raw += rgba[y*stride:(y+1)*stride]
    comp = zlib.compress(bytes(raw), 9)
    def chunk(typ, data):
        return struct.pack('>I', len(data)) + typ + data + struct.pack('>I', zlib.crc32(typ + data) & 0xFFFFFFFF)
    ihdr = struct.pack('>IIBBBBB', w, h, 8, 6, 0, 0, 0)
    return (b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', ihdr)
            + chunk(b'IDAT', comp) + chunk(b'IEND', b''))

def main():
    src = sys.argv[1]
    dst = sys.argv[2]
    dw = int(sys.argv[3]) if len(sys.argv) > 3 else 1000
    lr = int(sys.argv[4]) if len(sys.argv) > 4 else LINE_RGB[0]
    lg = int(sys.argv[5]) if len(sys.argv) > 5 else LINE_RGB[1]
    lb = int(sys.argv[6]) if len(sys.argv) > 6 else LINE_RGB[2]

    data = open(src, 'rb').read()
    w, h, rgb = decode_png(data)
    # 裁掉底部水印区（原图底部约 6%，水印在右下角）
    cut = int(h * 0.075)
    if cut > 0:
        h = h - cut
        rgb = rgb[:h*w*3]
    dh = max(1, round(h * dw / w))
    small = box_resize(w, h, rgb, dw, dh)
    rgba = to_dark_rgba(dw, dh, small, (lr, lg, lb))
    png = encode_png(dw, dh, rgba)
    open(dst, 'wb').write(png)
    print(f'{w}x{h} -> {dw}x{dh}  {len(data)} -> {len(png)} bytes')

if __name__ == '__main__':
    main()
