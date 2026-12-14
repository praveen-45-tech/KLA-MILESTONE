import sys
import json
import math

SQRT3 = math.sqrt(3.0)
S = SQRT3 / 2.0
HIT_EPS = 1e-7


def load_cases(path):
    with open(path, "r", encoding="utf-8") as f:
        text = f.read()
    cases = []
    depth = 0
    start = None
    for i, ch in enumerate(text):
        if ch == "{":
            if depth == 0:
                start = i
            depth += 1
        elif ch == "}":
            depth -= 1
            if depth == 0 and start is not None:
                cases.append(json.loads(text[start:i + 1]))
                start = None
    return cases


def hex_hits(cx, cy, a, x0, y0, x1, y1):
    if x1 <= cx - a + HIT_EPS or x0 >= cx + a - HIT_EPS:
        return False
    h2 = S * a
    if y1 <= cy - h2 + HIT_EPS or y0 >= cy + h2 - HIT_EPS:
        return False
    p = cx * S + cy * 0.5
    if x1 * S + y1 * 0.5 <= p - h2 + HIT_EPS or x0 * S + y0 * 0.5 >= p + h2 - HIT_EPS:
        return False
    q = -cx * S + cy * 0.5
    if -x0 * S + y1 * 0.5 <= q - h2 + HIT_EPS or -x1 * S + y0 * 0.5 >= q + h2 - HIT_EPS:
        return False
    return True


def lattice_cells(rects, a, ox, oy):
    dx = 1.5 * a
    dy = SQRT3 * a
    h2 = dy / 2.0
    found = set()
    for x0, y0, x1, y1 in rects:
        c0 = math.ceil((x0 - a - ox) / dx)
        c1 = math.floor((x1 + a - ox) / dx)
        for c in range(c0, c1 + 1):
            cx = ox + c * dx
            par = h2 if (c & 1) else 0.0
            r0 = math.ceil((y0 - h2 - oy - par) / dy)
            r1 = math.floor((y1 + h2 - oy - par) / dy)
            for r in range(r0, r1 + 1):
                if (c, r) in found:
                    continue
                if hex_hits(cx, oy + par + r * dy, a, x0, y0, x1, y1):
                    found.add((c, r))
    return found


def best_lattice(rects, a):
    dx = 1.5 * a
    dy = SQRT3 * a
    h2 = dy / 2.0
    area = sum((r[2] - r[0]) * (r[3] - r[1]) for r in rects)
    est = area / (1.5 * SQRT3 * a * a) + 4 * len(rects)
    budget = int(max(12, min(300, 300000 / max(est, 1.0))))

    big = sorted(rects, key=lambda r: -(r[2] - r[0]) * (r[3] - r[1]))[:8]
    anchors = []
    for x0, y0, x1, y1 in big:
        anchors.extend([
            ((x0 + x1) / 2.0, (y0 + y1) / 2.0),
            (x0, y0), (x1, y0), (x0, y1), (x1, y1),
            (x0 + a, y0 + h2), (x1 - a, y0 + h2),
            (x0 + a, y1 - h2), (x1 - a, y1 - h2),
        ])

    bx = min(r[0] for r in rects)
    by = min(r[1] for r in rects)
    g = 8
    grid = [(bx + i * 2 * dx / g, by + j * dy / g) for i in range(g) for j in range(g)]

    na = min(len(anchors), budget // 2)
    ng = max(1, budget - na)
    step = max(1, len(grid) // ng)
    cands = anchors[:na] + grid[::step][:ng]

    best = None
    seen = set()
    for ox, oy in cands:
        key = (round(ox, 6), round(oy, 6))
        if key in seen:
            continue
        seen.add(key)
        n = len(lattice_cells(rects, a, ox, oy))
        if best is None or n < best[0]:
            best = (n, ox, oy)
        if n == 1:
            break

    if best[0] > 1 and est < 3000:
        n, ox, oy = best
        s = a / 8.0
        dirs = [(1, 0), (-1, 0), (0, 1), (0, -1), (1, 1), (1, -1), (-1, 1), (-1, -1)]
        rounds = 0
        while s > a / 200.0 and rounds < 60:
            rounds += 1
            moved = False
            for ddx, ddy in dirs:
                m = len(lattice_cells(rects, a, ox + ddx * s, oy + ddy * s))
                if m < n:
                    n, ox, oy = m, ox + ddx * s, oy + ddy * s
                    moved = True
                    break
            if not moved:
                s /= 2.0
        best = (n, ox, oy)
    return best[1], best[2]


def make_clusters(rects, a):
    n = len(rects)
    parent = list(range(n))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    for i in range(n):
        for j in range(i + 1, n):
            p, q = rects[i], rects[j]
            if p[0] - a <= q[2] + a and q[0] - a <= p[2] + a and p[1] - a <= q[3] + a and q[1] - a <= p[3] + a:
                ri, rj = find(i), find(j)
                if ri != rj:
                    parent[ri] = rj

    groups = {}
    for i in range(n):
        groups.setdefault(find(i), []).append(rects[i])
    return list(groups.values())


def solve_case(tc):
    care = tc.get("care_areas", [])
    if not care:
        return []
    side = float(tc["side"])
    stage_error = float(tc.get("stage_error", 0.0))
    a = side - (2.0 * stage_error) / SQRT3
    if a <= 1e-9:
        a = side * 0.1

    rects = []
    for r in care:
        x, y, w, h = float(r[0]), float(r[1]), float(r[2]), float(r[3])
        if w > 0 and h > 0:
            rects.append((x, y, x + w, y + h))

    dx = 1.5 * a
    dy = SQRT3 * a
    shots = []
    for cluster in make_clusters(rects, a):
        ox, oy = best_lattice(cluster, a)
        for c, r in lattice_cells(cluster, a, ox, oy):
            cx = ox + c * dx
            cy = oy + r * dy + ((dy / 2.0) if (c & 1) else 0.0)
            shots.append((round(cx, 6), round(cy, 6)))

    shots = sorted(set(shots))
    return [[x, y] for x, y in shots]


def main():
    in_path = sys.argv[1] if len(sys.argv) > 1 else "Milestone1_input(1).json"
    out_path = sys.argv[2] if len(sys.argv) > 2 else "output.json"
    cases = load_cases(in_path)
    results = [solve_case(tc) for tc in cases]
    with open(out_path, "w", encoding="utf-8") as out:
        out.write("[\n")
        for i, shots in enumerate(results):
            body = ", ".join("[%.6f, %.6f]" % (x, y) for x, y in shots)
            out.write("[" + body + "]" + ("," if i + 1 < len(results) else "") + "\n")
        out.write("]\n")
    print("Done: %d cases, shot counts: %s" % (len(results), [len(r) for r in results]))


if __name__ == "__main__":
    main() 
