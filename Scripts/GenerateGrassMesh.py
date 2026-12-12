import argparse
import math
import random
from pathlib import Path


def generate_cluster(blade_count, segments, seed):
    rng = random.Random(seed)
    vertices = []
    uvs = []
    faces = []

    for blade in range(blade_count):
        angle = blade * 2.399963229728653 + rng.uniform(-0.35, 0.35)
        radius = 5.7 * math.sqrt((blade + 0.5) / blade_count)

        base_x = math.cos(angle) * radius
        base_y = math.sin(angle) * radius
        height = rng.uniform(14.0, 23.0)
        width = rng.uniform(0.52, 0.91)
        lean = rng.uniform(2.0, 6.0)
        bend_angle = angle + rng.uniform(-0.8, 0.8)

        dx = math.cos(bend_angle)
        dy = math.sin(bend_angle)
        side_x = -dy
        side_y = dx

        first = len(vertices) + 1

        for step in range(segments):
            t = step / segments
            curve = t * t
            half_width = 0.5 * width * (1.0 - 0.65 * t)

            center_x = base_x + dx * lean * curve
            center_y = base_y + dy * lean * curve
            center_z = height * t

            for side, u in [(-1.0, 0.0), (1.0, 1.0)]:
                x = center_x + side_x * half_width * side
                y = center_y + side_y * half_width * side

                vertices.append((x, y, center_z))
                uvs.append((u, t))

        vertices.append((
            base_x + dx * lean,
            base_y + dy * lean,
            height
        ))
        uvs.append((0.5, 1.0))

        for step in range(segments - 1):
            a = first + step * 2
            b = a + 1
            c = a + 2
            d = a + 3

            faces.append((a, b, c))
            faces.append((c, b, d))

        last = first + (segments - 1) * 2
        faces.append((last, last + 1, last + 2))

    return vertices, uvs, faces


def write_obj(path, vertices, uvs, faces):
    if path.exists():
        raise FileExistsError(f"Refusing to overwrite {path}")

    with path.open("x", encoding="ascii", newline="\n") as stream:
        stream.write("# GrassGame procedural grass cluster\n")
        stream.write("# Units: centimetres; vertical axis: Z\n")
        stream.write(f"o {path.stem}\n")

        for x, y, z in vertices:
            stream.write(f"v {x:.6f} {y:.6f} {z:.6f}\n")

        for u, v in uvs:
            stream.write(f"vt {u:.6f} {v:.6f}\n")

        stream.write("s off\n")

        for a, b, c in faces:
            stream.write(f"f {a}/{a} {b}/{b} {c}/{c}\n")


def validate_mesh(vertices, uvs, faces):
    if len(vertices) != len(uvs):
        raise ValueError("Vertex and UV counts differ")

    if not vertices or not faces:
        raise ValueError("Mesh is empty")

    for vertex in vertices:
        if not all(math.isfinite(value) for value in vertex):
            raise ValueError("Invalid vertex coordinate")

    for face in faces:
        if min(face) < 1 or max(face) > len(vertices):
            raise ValueError("Face references an invalid vertex")

        if len(set(face)) != 3:
            raise ValueError("Degenerate face indices")

        a, b, c = (vertices[index - 1] for index in face)
        ab = tuple(b[i] - a[i] for i in range(3))
        ac = tuple(c[i] - a[i] for i in range(3))

        cross = (
            ab[1] * ac[2] - ab[2] * ac[1],
            ab[2] * ac[0] - ab[0] * ac[2],
            ab[0] * ac[1] - ab[1] * ac[0]
        )

        if sum(value * value for value in cross) < 1.0e-12:
            raise ValueError("Zero-area triangle")

    if min(v[2] for v in vertices) != 0.0:
        raise ValueError("Grass roots must be at height zero")

    if max(v[2] for v in vertices) > 25.0:
        raise ValueError("Grass mesh exceeds expected height")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument(
        "--output",
        type=Path,
        default=Path(__file__).resolve().parents[1] / "SourceAssets" / "Grass"
    )
    args = parser.parse_args()

    args.output.mkdir(parents=True, exist_ok=True)

    levels = [
        (0, 14, 3),
        (1, 9, 2),
        (2, 5, 1)
    ]

    for level, blades, segments in levels:
        vertices, uvs, faces = generate_cluster(blades, segments, 73129)
        validate_mesh(vertices, uvs, faces)

        path = args.output / f"SM_GrassCluster_LOD{level}.obj"
        write_obj(path, vertices, uvs, faces)

        print(
            f"LOD{level}: blades={blades}, "
            f"vertices={len(vertices)}, "
            f"triangles={len(faces)}, "
            f"height={max(v[2] for v in vertices):.2f} cm"
        )

    print("GRASS_MESH_GENERATION_PASSED")


if __name__ == "__main__":
    main()
