"""Generate a simple lock icon as ICO file using only Python stdlib."""
import struct, zlib, math

def create_png(width, height, rgba_data):
    """Create a PNG file from raw RGBA pixel data."""
    def chunk(chunk_type, data):
        c = chunk_type + data
        crc = struct.pack('>I', zlib.crc32(c) & 0xFFFFFFFF)
        return struct.pack('>I', len(data)) + c + crc

    header = b'\x89PNG\r\n\x1a\n'
    ihdr = chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 6, 0, 0, 0))

    raw = b''
    stride = width * 4
    for y in range(height):
        raw += b'\x00'  # filter none
        raw += rgba_data[y * stride:(y + 1) * stride]

    idat = chunk(b'IDAT', zlib.compress(raw))
    iend = chunk(b'IEND', b'')
    return header + ihdr + idat + iend

def draw_lock_icon(size):
    """Draw a simple padlock icon, returns RGBA bytes."""
    pixels = bytearray(size * size * 4)
    cx, cy = size / 2, size / 2
    s = size / 32.0  # scale factor

    def set_pixel(x, y, r, g, b, a=255):
        ix, iy = int(x), int(y)
        if 0 <= ix < size and 0 <= iy < size:
            off = (iy * size + ix) * 4
            # alpha blend
            if a < 255 and pixels[off + 3] > 0:
                sa = a / 255.0
                da = pixels[off + 3] / 255.0
                oa = sa + da * (1 - sa)
                if oa > 0:
                    pixels[off]     = int((r * sa + pixels[off]     * da * (1 - sa)) / oa)
                    pixels[off + 1] = int((g * sa + pixels[off + 1] * da * (1 - sa)) / oa)
                    pixels[off + 2] = int((b * sa + pixels[off + 2] * da * (1 - sa)) / oa)
                    pixels[off + 3] = int(oa * 255)
            else:
                pixels[off] = r; pixels[off+1] = g; pixels[off+2] = b; pixels[off+3] = a

    def fill_circle(cx, cy, radius, r, g, b, a=255):
        for y in range(int(cy - radius - 1), int(cy + radius + 2)):
            for x in range(int(cx - radius - 1), int(cx + radius + 2)):
                d = math.sqrt((x - cx)**2 + (y - cy)**2)
                if d <= radius + 0.5:
                    aa = a if d <= radius - 0.5 else int(a * max(0, radius + 0.5 - d))
                    set_pixel(x, y, r, g, b, aa)

    def fill_rect(x1, y1, x2, y2, r, g, b, a=255):
        for y in range(int(y1), int(y2) + 1):
            for x in range(int(x1), int(x2) + 1):
                set_pixel(x, y, r, g, b, a)

    def fill_rounded_rect(x1, y1, x2, y2, radius, r, g, b, a=255):
        fill_rect(x1 + radius, y1, x2 - radius, y2, r, g, b, a)
        fill_rect(x1, y1 + radius, x2, y2 - radius, r, g, b, a)
        fill_circle(x1 + radius, y1 + radius, radius, r, g, b, a)
        fill_circle(x2 - radius, y1 + radius, radius, r, g, b, a)
        fill_circle(x1 + radius, y2 - radius, radius, r, g, b, a)
        fill_circle(x2 - radius, y2 - radius, radius, r, g, b, a)

    def draw_ring(cx, cy, r_outer, r_inner, r, g, b, a=255):
        for y in range(int(cy - r_outer - 1), int(cy + r_outer + 2)):
            for x in range(int(cx - r_outer - 1), int(cx + r_outer + 2)):
                d = math.sqrt((x - cx)**2 + (y - cy)**2)
                if r_inner <= d <= r_outer:
                    if d <= r_inner + 0.5 or d >= r_outer - 0.5:
                        factor = min(d - r_inner, r_outer - d)
                        aa = int(a * max(0, min(1, factor + 0.5)))
                    else:
                        aa = a
                    set_pixel(x, y, r, g, b, aa)

    # Colors
    gold = (255, 193, 7)
    gold_dark = (200, 150, 0)
    keyhole_color = (60, 50, 30)
    bg_blue = (66, 133, 244)

    # Background circle
    fill_circle(cx, cy, 15 * s, bg_blue[0], bg_blue[1], bg_blue[2])

    # Lock body (rounded rect)
    body_left = cx - 8 * s
    body_right = cx + 8 * s
    body_top = cy - 1 * s
    body_bottom = cy + 12 * s
    fill_rounded_rect(body_left, body_top, body_right, body_bottom, 2.5 * s,
                      gold[0], gold[1], gold[2])

    # Lock shackle (arc/ring)
    shackle_cx = cx
    shackle_cy = cy - 1 * s
    draw_ring(shackle_cx, shackle_cy - 5 * s, 7 * s, 4.5 * s,
              gold_dark[0], gold_dark[1], gold_dark[2])

    # Keyhole
    fill_circle(cx, cy + 4 * s, 2.2 * s, keyhole_color[0], keyhole_color[1], keyhole_color[2])
    fill_rect(cx - 1 * s, cy + 4 * s, cx + 1 * s, cy + 8.5 * s,
              keyhole_color[0], keyhole_color[1], keyhole_color[2])

    return bytes(pixels)

def create_ico(rgba_data, size):
    """Wrap PNG data into ICO format."""
    png_data = create_png(size, size, rgba_data)

    # ICO header
    header = struct.pack('<HHH', 0, 1, 1)  # reserved, type=icon, count=1

    # Directory entry
    offset = 6 + 16  # header + 1 entry
    entry = struct.pack('<BBBBHHII',
                        size if size < 256 else 0,  # width
                        size if size < 256 else 0,  # height
                        0,    # color count
                        0,    # reserved
                        1,    # color planes
                        32,   # bits per pixel
                        len(png_data),  # size of data
                        offset)           # offset to data

    return header + entry + png_data

# Generate multiple sizes
sizes = [16, 32, 48, 64, 128, 256]
images = []

for sz in sizes:
    rgba = draw_lock_icon(sz)
    png = create_png(sz, sz, rgba)
    images.append((sz, png))

# Build multi-size ICO
header = struct.pack('<HHH', 0, 1, len(images))
offset = 6 + 16 * len(images)
entries = b''
data = b''
for sz, png in images:
    entries += struct.pack('<BBBBHHII',
                           sz if sz < 256 else 0,
                           sz if sz < 256 else 0,
                           0, 0, 1, 32, len(png), offset)
    data += png
    offset += len(png)

ico = header + entries + data
with open(r'C:\prj\passwd\passwd-tool\assets\app.ico', 'wb') as f:
    f.write(ico)
print(f"Generated app.ico ({len(ico)} bytes, {len(images)} sizes)")
