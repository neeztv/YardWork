"""Procedural string trimmer mesh (OBJ, cm, Z up, X forward).

Origin = rear handle grip. Head sits ~(150, 0, -95) relative to it, matching
UGrassTrimmerComponent offsets after attachment. Material groups:
Body (orange plastic), Metal (shaft), Rubber (grips, guard), Line (nylon).
"""
import argparse
import math
from pathlib import Path


class Mesh:
    def __init__(self):
        self.v, self.groups = [], {}

    def add_face(self, group, idx):
        self.groups.setdefault(group, []).append(idx)

    def tube(self, group, a, b, r0, r1=None, seg=16, caps=True):
        r1 = r0 if r1 is None else r1
        ax = [b[i] - a[i] for i in range(3)]
        ln = math.sqrt(sum(c * c for c in ax))
        d = [c / ln for c in ax]
        up = (0, 0, 1) if abs(d[2]) < 0.9 else (1, 0, 0)
        u = norm(cross(d, up))
        w = cross(d, u)
        base = len(self.v)
        for p, r in ((a, r0), (b, r1)):
            for s in range(seg):
                t = 2 * math.pi * s / seg
                c, sn = math.cos(t) * r, math.sin(t) * r
                self.v.append(tuple(p[i] + u[i] * c + w[i] * sn for i in range(3)))
        for s in range(seg):
            n = (s + 1) % seg
            self.add_face(group, (base + s, base + n, base + seg + n, base + seg + s))
        if caps:
            self.add_face(group, tuple(base + s for s in reversed(range(seg))))
            self.add_face(group, tuple(base + seg + s for s in range(seg)))

    def ellipsoid(self, group, c, r, seg=20, rings=12):
        base = len(self.v)
        for j in range(rings + 1):
            ph = math.pi * j / rings
            for s in range(seg):
                th = 2 * math.pi * s / seg
                self.v.append((c[0] + r[0] * math.sin(ph) * math.cos(th),
                               c[1] + r[1] * math.sin(ph) * math.sin(th),
                               c[2] + r[2] * math.cos(ph)))
        for j in range(rings):
            for s in range(seg):
                n = (s + 1) % seg
                a, b = base + j * seg, base + (j + 1) * seg
                self.add_face(group, (a + s, b + s, b + n, a + n))

    def box(self, group, c, h):
        base = len(self.v)
        for z in (-1, 1):
            for y in (-1, 1):
                for x in (-1, 1):
                    self.v.append((c[0] + x * h[0], c[1] + y * h[1], c[2] + z * h[2]))
        for f in ((0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4),
                  (2, 6, 7, 3), (0, 4, 6, 2), (1, 3, 7, 5)):
            self.add_face(group, tuple(base + i for i in f))

    def write(self, path):
        with path.open("w", encoding="ascii", newline="\n") as f:
            f.write("# GrassGame procedural trimmer\n")
            for x, y, z in self.v:
                f.write(f"v {x:.4f} {y:.4f} {z:.4f}\n")
            for g, faces in self.groups.items():
                f.write(f"g {g}\nusemtl M_Trimmer_{g}\n")
                for face in faces:
                    f.write("f " + " ".join(str(i + 1) for i in face) + "\n")


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def norm(a):
    l = math.sqrt(sum(c * c for c in a))
    return tuple(c / l for c in a)


def build():
    m = Mesh()
    head = (150.0, 0.0, -95.0)
    motor = (-14.0, 0.0, 6.0)
    # Engine: housing, fuel tank, recoil starter, air filter cover.
    m.ellipsoid("Body", motor, (15, 11, 12))
    m.ellipsoid("Body", (-20, 0, -5), (10, 9, 6))
    m.tube("Rubber", (-14, 11, 6), (-14, 14, 6), 7, seg=20)
    m.box("Body", (-24, 0, 16), (6, 7, 3))
    m.tube("Metal", (-28, 7, 2), (-36, 7, 0), 2.2, seg=10)  # exhaust
    # Shaft, bent near the head.
    bend = (130.0, 0.0, -78.0)
    m.tube("Metal", (0, 0, 4), bend, 1.4, seg=14)
    m.tube("Metal", bend, (head[0], 0, head[2] + 8), 1.4, seg=14)
    # Rear grip with throttle trigger.
    m.tube("Rubber", (2, 0, 4), (24, 0, -2), 2.0, seg=14)
    m.box("Body", (14, 0, -4), (4, 1.2, 2.5))
    # Bike handle bar.
    hb = (60.0, 0.0, -22.0)
    m.box("Body", hb, (3, 4, 3))
    m.tube("Metal", (hb[0], -24, hb[2] + 14), (hb[0], 24, hb[2] + 14), 1.1, seg=12)
    m.tube("Metal", hb, (hb[0], 0, hb[2] + 14), 1.2, seg=12)
    for y in (-24, 24):
        m.tube("Rubber", (hb[0], y, hb[2] + 14), (hb[0], y * 1.4, hb[2] + 14), 1.8, seg=12)
    # Gear head, guard and spool with nylon line.
    m.tube("Metal", (head[0], 0, head[2] + 8), (head[0], 0, head[2] + 2), 3.2, seg=16)
    m.tube("Rubber", (head[0] - 14, 0, head[2] + 5), (head[0] - 13, 0, head[2] + 7), 15, 15, seg=24)
    m.tube("Body", head, (head[0], 0, head[2] + 2), 5.5, seg=20)
    for a in (0, math.pi):
        end = (head[0] + math.cos(a) * 14, math.sin(a) * 14, head[2] + 0.8)
        m.tube("Line", (head[0], 0, head[2] + 0.8), end, 0.18, seg=4, caps=False)
    return m


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--output", type=Path,
                   default=Path(__file__).resolve().parents[1] / "SourceAssets" / "Trimmer")
    out = p.parse_args().output
    out.mkdir(parents=True, exist_ok=True)
    mesh = build()
    target = out / "SM_Trimmer.obj"
    mesh.write(target)
    faces = sum(len(f) for f in mesh.groups.values())
    print(f"TRIMMER_MESH: vertices={len(mesh.v)} faces={faces} groups={list(mesh.groups)}")


if __name__ == "__main__":
    main()
