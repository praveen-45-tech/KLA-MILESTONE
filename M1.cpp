import math

SQRT3 = 1.73205080756887729352
EPS = 1e-9

TEST_CASES = [
    {
        "side": 10.0,
        "stage_error": 1.2,
        "coverage_target": 80.0,
        "care_areas": [
            [0.0, 0.0, 4.0, 4.0],
            [10.0, 0.0, 4.0, 4.0],
            [19.0, 0.0, 4.0, 4.0],
            [11.0, 30.0, 4.0, 4.0]
        ]
    }
]

def is_point_in_hex(px, py, cx, cy, a):
    dx = abs(px - cx)
    dy = abs(py - cy)
    if dx > a or dy > (SQRT3 * 0.5) * a:
        return False
    return (SQRT3 * dx + dy) <= (SQRT3 * a + EPS)

def run_greedy_grid(care_areas, a_eff, ox, oy, sample_points, point_weights, target_area):
    num_points = len(sample_points)
    dx = 1.5 * a_eff
    dy = SQRT3 * a_eff

    candidates = []
    seen_hex = set()

    for r in care_areas:
        rx, ry, rw, rh = float(r[0]), float(r[1]), float(r[2]), float(r[3])
        col_min = math.floor((rx - ox - a_eff) / dx) - 1
        col_max = math.ceil((rx + rw - ox + a_eff) / dx) + 1
        row_min = math.floor((ry - oy - dy) / dy) - 1
        row_max = math.ceil((ry + rh - oy + dy) / dy) + 1

        for c in range(col_min, col_max + 1):
            for row in range(row_min, row_max + 1):
                if (c, row) not in seen_hex:
                    seen_hex.add((c, row))
                    cx = ox + c * dx
                    cy = oy + row * dy + ((0.5 * dy) if (c % 2 != 0) else 0.0)
                    candidates.append((cx, cy))

        if rw <= a_eff and rh <= dy:
            candidates.append((rx + rw * 0.5, ry + rh * 0.5))

    num_cands = len(candidates)
    cand_covers = [[] for _ in range(num_cands)]
    cand_gain = [0.0] * num_cands

    for c_idx, (cx, cy) in enumerate(candidates):
        gain = 0.0
        covered_list = cand_covers[c_idx]
        for p_idx, (px, py) in enumerate(sample_points):
            if is_point_in_hex(px, py, cx, cy, a_eff):
                covered_list.append(p_idx)
                gain += point_weights[p_idx]
        cand_gain[c_idx] = gain

    selected_shots = []
    point_covered = [False] * num_points
    cand_used = [False] * num_cands
    covered_area = 0.0

    while covered_area < target_area and len(selected_shots) < 20000:
        best_cand = -1
        best_gain = 0.0

        for c_idx in range(num_cands):
            if not cand_used[c_idx] and cand_gain[c_idx] > best_gain + EPS:
                best_gain = cand_gain[c_idx]
                best_cand = c_idx

        if best_cand == -1 or best_gain <= EPS:
            break

        cand_used[best_cand] = True
        cx, cy = candidates[best_cand]
        selected_shots.append([round(cx, 6), round(cy, 6)])

        for p_idx in cand_covers[best_cand]:
            if not point_covered[p_idx]:
                point_covered[p_idx] = True
                covered_area += point_weights[p_idx]

        for c_idx in range(num_cands):
            if cand_used[c_idx] or cand_gain[c_idx] <= EPS:
                continue
            new_gain = 0.0
            for p_idx in cand_covers[c_idx]:
                if not point_covered[p_idx]:
                    new_gain += point_weights[p_idx]
            cand_gain[c_idx] = new_gain

    return selected_shots

def solve_case(tc):
    care_areas = tc.get("care_areas", [])
    if not care_areas:
        return []

    side = float(tc["side"])
    stage_error = float(tc.get("stage_error", 0.0))
    coverage_target = float(tc.get("coverage_target", 100.0))

    a_eff = side - (2.0 * stage_error) / SQRT3
    if a_eff <= EPS:
        a_eff = side * 0.1

    dy = SQRT3 * a_eff

    sample_points = []
    point_weights = []

    max_area = -1.0
    anchor_x, anchor_y = float(care_areas[0][0]), float(care_areas[0][1])

    for r in care_areas:
        rx, ry, rw, rh = float(r[0]), float(r[1]), float(r[2]), float(r[3])
        area = rw * rh
        if area > max_area:
            max_area = area
            anchor_x, anchor_y = rx, ry

        if rw <= a_eff and rh <= dy:
            sample_points.append((rx + rw * 0.5, ry + rh * 0.5))
            point_weights.append(area)
        else:
            nx = max(1, min(25, math.ceil(rw / (a_eff * 0.35))))
            ny = max(1, min(25, math.ceil(rh / (dy * 0.35))))
            cell_w = rw / nx
            cell_h = rh / ny
            cell_area = cell_w * cell_h

            for i in range(nx):
                px = rx + (i + 0.5) * cell_w
                for j in range(ny):
                    py = ry + (j + 0.5) * cell_h
                    sample_points.append((px, py))
                    point_weights.append(cell_area)

    if not sample_points:
        return []

    total_area = sum(point_weights)
    target_area = total_area * (coverage_target / 100.0) - EPS

    offsets = [
        (anchor_x, anchor_y),
        (anchor_x + a_eff * 0.5, anchor_y + dy * 0.5),
        (0.0, 0.0)
    ]

    best_shots = []
    for idx, (ox, oy) in enumerate(offsets):
        shots = run_greedy_grid(care_areas, a_eff, ox, oy, sample_points, point_weights, target_area)
        if idx == 0 or (shots and len(shots) < len(best_shots)):
            best_shots = shots
        if len(care_areas) > 2000:
            break

    return best_shots

def main():
    results = [solve_case(tc) for tc in TEST_CASES]

    print("[")
    for i, shots in enumerate(results):
        print("  [")
        for j, (cx, cy) in enumerate(shots):
            comma = "," if j + 1 < len(shots) else ""
            print(f"    [{cx:.6f}, {cy:.6f}]{comma}")
        comma = "," if i + 1 < len(results) else ""
        print(f"  ]{comma}")
    print("]")

if __name__ == "__main__":
    main()
