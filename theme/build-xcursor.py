#!/usr/bin/env python3
"""Build the InfernoFlat XCursor theme from `infpreview export` output.

    build-xcursor.py OUT_THEME_DIR EXPORT_DIR[:NOMINAL] ...

Each EXPORT_DIR holds meta.txt (name P L hx hy frames delay_ms), names.txt
(cursor-name shape-name) and one folder of raw premultiplied BGRA frames per
shape. Frames are cropped to what the cursor ever covers, so the files stay small.
"""
import os
import struct
import sys

IMAGE_TYPE = 0xFFFD0002


def load_export(path):
    shapes = {}
    with open(os.path.join(path, "meta.txt")) as f:
        for line in f:
            name, p, _l, hx, hy, frames, delay = line.split()
            p, frames, delay = int(p), int(frames), int(delay)
            data = []
            for i in range(frames):
                with open(os.path.join(path, name, f"{i:03d}.bgra"), "rb") as fr:
                    data.append(fr.read())
            shapes[name] = dict(p=p, hx=float(hx), hy=float(hy), delay=delay, frames=data)
    names = []
    with open(os.path.join(path, "names.txt")) as f:
        for line in f:
            cname, sname = line.split()
            names.append((cname, sname))
    return shapes, names


def crop_box(sh):
    p = sh["p"]
    x0, y0, x1, y1 = p, p, -1, -1
    for fr in sh["frames"]:
        for y in range(p):
            row = fr[y * p * 4:(y + 1) * p * 4]
            alphas = row[3::4]
            if not any(alphas):
                continue
            xs = [i for i, a in enumerate(alphas) if a]
            x0, x1 = min(x0, xs[0]), max(x1, xs[-1])
            y0, y1 = min(y0, y), max(y1, y)
    hx, hy = int(round(sh["hx"] * p / p)), int(round(sh["hy"]))
    # the hotspot must lie inside the image
    x0, y0 = min(x0, hx), min(y0, hy)
    x1, y1 = max(x1, hx), max(y1, hy)
    return x0, y0, x1 + 1, y1 + 1


def images_for(sh, nominal, scale):
    p = sh["p"]
    x0, y0, x1, y1 = crop_box(sh)
    w, h = x1 - x0, y1 - y0
    hx = int(round(sh["hx"] * scale)) - x0
    hy = int(round(sh["hy"] * scale)) - y0
    out = []
    for fr in sh["frames"]:
        pix = b"".join(fr[(y * p + x0) * 4:(y * p + x1) * 4] for y in range(y0, y1))
        out.append((nominal, w, h, hx, hy, sh["delay"], pix))
    return out


def write_xcursor(path, images):
    ntoc = len(images)
    header = struct.pack("<4sIII", b"Xcur", 16, 0x10000, ntoc)
    pos = 16 + ntoc * 12
    toc, chunks = [], []
    for nominal, w, h, hx, hy, delay, pix in images:
        toc.append(struct.pack("<III", IMAGE_TYPE, nominal, pos))
        chunk = struct.pack("<IIIIIIIII", 36, IMAGE_TYPE, nominal, 1, w, h, hx, hy, delay) + pix
        chunks.append(chunk)
        pos += len(chunk)
    with open(path, "wb") as f:
        f.write(header)
        f.write(b"".join(toc))
        f.write(b"".join(chunks))


def main():
    out = sys.argv[1]
    exports = []
    for arg in sys.argv[2:]:
        path, _, nominal = arg.partition(":")
        exports.append((path, int(nominal or 24)))
    cursors = os.path.join(out, "cursors")
    os.makedirs(cursors, exist_ok=True)

    per_shape = {}
    names = []
    for path, nominal in exports:
        shapes, names = load_export(path)
        for sname, sh in shapes.items():
            per_shape.setdefault(sname, []).extend(images_for(sh, nominal, 1.0))

    for sname, images in per_shape.items():
        write_xcursor(os.path.join(cursors, sname), images)
    for cname, sname in names:
        link = os.path.join(cursors, cname)
        if cname == sname:
            continue
        if os.path.lexists(link):
            os.remove(link)
        os.symlink(sname, link)

    with open(os.path.join(out, "index.theme"), "w") as f:
        f.write("[Icon Theme]\nName=InfernoFlat\nComment=Inferno Flat: continuously animated flat flame cursors (also the fallback for the inferno Hyprland plugin)\nInherits=Adwaita\n")
    total = sum(os.path.getsize(os.path.join(cursors, n)) for n in per_shape)
    print(f"{len(per_shape)} cursors, {len(names)} names, {total / 1e6:.1f} MB in {out}")


if __name__ == "__main__":
    main()
