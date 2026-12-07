import struct, os

def add_box(tris, x0, y0, z0, x1, y1, z1):
    if x1 <= x0 or y1 <= y0 or z1 <= z0: return
    v = [(x0,y0,z0),(x1,y0,z0),(x1,y1,z0),(x0,y1,z0),(x0,y0,z1),(x1,y0,z1),(x1,y1,z1),(x0,y1,z1)]
    faces = [((0,0,-1),(0,3,2,1)),((0,0,1),(4,5,6,7)),((0,-1,0),(0,1,5,4)),((0,1,0),(2,3,7,6)),((-1,0,0),(0,4,7,3)),((1,0,0),(1,2,6,5))]
    for n, (a,b,c,d) in faces:
        tris.append((n, v[a], v[b], v[c]))
        tris.append((n, v[a], v[c], v[d]))

def write_stl(path, tris):
    with open(path, "wb") as f:
        f.write(b"OpenSimWheel GRID DDU-5 GT-Omega".ljust(80, b"\0"))
        f.write(struct.pack("<I", len(tris)))
        for n, p1, p2, p3 in tris: f.write(struct.pack("<12fH", *n, *p1, *p2, *p3, 0))
    print(f"[OK] {path} ({len(tris)} triangoli)")

out = os.path.expanduser("~/OpenSimWheel_Linux_Bridge_dev/3d_print")
W, H, D, T, r_h = 94.0, 66.0, 14.0, 3.0, 2.2

# 1. Guscio anteriore (finestra 74 x 49.5 mm)
wx0, wy0, wx1, wy1 = 10.0, 8.25, 84.0, 57.75
front = []
add_box(front, 0, 0, 0, W, wy0, T); add_box(front, 0, wy1, 0, W, H, T)
add_box(front, 0, wy0, 0, wx0, wy1, T); add_box(front, wx1, wy0, 0, W, wy1, T)
add_box(front, 0, 0, T, W, T, D); add_box(front, 0, H-T, T, W, H, D)
add_box(front, 0, T, T, T, H-T, D); add_box(front, W-T, T, T, W, H-T, D)
write_stl(f"{out}/ddu5_front.stl", front)

# 2. Guscio posteriore (USB-C sinistra, aerazione, fori M4 50x50)
D2, back = 16.0, []
xs = [0.0, 22.0-r_h, 22.0+r_h, 72.0-r_h, 72.0+r_h, W]
ys = [0.0, 8.0-r_h, 8.0+r_h, 58.0-r_h, 58.0+r_h, H]
for ix in range(5):
    for iy in range(5):
        if ix in (1,3) and iy in (1,3): continue
        add_box(back, xs[ix], ys[iy], 0, xs[ix+1], ys[iy+1], T)
add_box(back, 0, 0, T, W, T, D2); add_box(back, W-T, T, T, W, H-T, D2)
for sx in range(12, 82, 10): add_box(back, sx, H-T, T, sx+6, H, D2)
add_box(back, 0, H-T, T, 12, H, D2); add_box(back, 82, H-T, T, W, H, D2)
add_box(back, 0, T, T, T, 24.0, D2); add_box(back, 0, 40.0, T, T, H-T, D2); add_box(back, 0, 24.0, T, T, 40.0, 5.0)
write_stl(f"{out}/ddu5_back.stl", back)

# 3. Staffa rialzata GT Omega (h=138 mm + asole M6)
BW, BH, BL, BT, r_m6 = 76.0, 138.0, 62.0, 5.0, 3.3
br = []
vx = [0.0, 13.0-r_h, 13.0+r_h, 63.0-r_h, 63.0+r_h, BW]
vy = [0.0, 80.0-r_h, 80.0+r_h, 130.0-r_h, 130.0+r_h, BH]
for ix in range(5):
    for iy in range(5):
        if ix in (1,3) and iy in (1,3): continue
        add_box(br, vx[ix], vy[iy], 0, vx[ix+1], vy[iy+1], BT)
bx = [0.0, 16.0-r_m6, 16.0+r_m6, 60.0-r_m6, 60.0+r_m6, BW]
by = [0.0, 14.0, 44.0, BL]
for ix in range(5):
    for iy in range(3):
        if ix in (1,3) and iy == 1: continue
        add_box(br, bx[ix], 0, by[iy], bx[ix+1], BT, by[iy+1])
for s in range(13):
    add_box(br, 0, BT, BT, BT, BT+(s+1)*4.5, BT+(13-s)*3.8)
    add_box(br, BW-BT, BT, BT, BW, BT+(s+1)*4.5, BT+(13-s)*3.8)
write_stl(f"{out}/ddu5_rig_bracket.stl", br)
