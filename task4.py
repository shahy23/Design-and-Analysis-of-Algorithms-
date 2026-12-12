"""Task 4 - Point Coloring  (technique: Iterative Improvement)

colorPoints(n, points) -> colors   ('B' = black, 'W' = white)

Every horizontal / vertical line must contain equally many black and white
points, or differ by exactly one.

Model: every row (same y) and every column (same x) is a vertex; every point
(x, y) is an edge joining its row-vertex and its column-vertex.
Black point  = edge oriented row -> column
White point  = edge oriented column -> row
For a vertex v let d(v) = out(v) - in(v).  Line balanced  <=>  |d(v)| <= 1.
"""
import sys
from collections import deque


def color_points(n, points):
    row_id, col_id = {}, {}
    pr, pc = [0] * n, [0] * n          # row / column vertex of each point
    for i, (x, y) in enumerate(points):
        if y not in row_id:
            row_id[y] = len(row_id)
        pr[i] = row_id[y]
    R = len(row_id)
    for i, (x, y) in enumerate(points):
        if x not in col_id:
            col_id[x] = R + len(col_id)
        pc[i] = col_id[x]
    V = R + len(col_id)

    inc = [[] for _ in range(V)]
    for i in range(n):
        inc[pr[i]].append(i)
        inc[pc[i]].append(i)

    # ---- initial solution: greedy, pick the colour that helps row+column most
    black = [False] * n
    bal = [0] * V                      # black - white per line
    for i in range(n):
        b = bal[pr[i]] + bal[pc[i]] <= 0
        black[i] = b
        s = 1 if b else -1
        bal[pr[i]] += s
        bal[pc[i]] += s

    # d[v] = out - in
    d = [0] * V
    for i in range(n):
        s = 1 if black[i] else -1      # row: out if black ; column: out if white
        d[pr[i]] += s
        d[pc[i]] -= s

    def is_out(v, i):
        return black[i] if v < R else not black[i]

    def improve(u):
        """One improving step from u (|d[u]| >= 2). Reverses an alternating path."""
        forward = d[u] >= 2            # follow out-edges (else in-edges backwards)
        par = {u: None}
        q = deque([u])
        while q:
            v = q.popleft()
            if v != u and ((forward and d[v] <= -1) or (not forward and d[v] >= 1)):
                w = v
                while par[w] is not None:      # flip edges on the path
                    p, e = par[w]
                    black[e] = not black[e]
                    w = p
                step = 2 if forward else -2
                d[u] -= step
                d[v] += step
                return
            for e in inc[v]:
                if is_out(v, e) == forward:
                    nx = pc[e] if v == pr[e] else pr[e]
                    if nx not in par:
                        par[nx] = (v, e)
                        q.append(nx)
        raise RuntimeError("no improving path (cannot happen)")

    # ---- iterative improvement: sum of d^2 drops by >= 4 each step
    changed = True
    while changed:
        changed = False
        for v in range(V):
            while abs(d[v]) >= 2:
                improve(v)
                changed = True

    return ['B' if b else 'W' for b in black]


def check(points, colors):
    lines = {}
    for (x, y), c in zip(points, colors):
        for key in (('r', y), ('c', x)):
            lines[key] = lines.get(key, 0) + (1 if c == 'B' else -1)
    return all(abs(v) <= 1 for v in lines.values())


def main():
    data = sys.stdin.read().split()
    n = int(data[0])
    pts = [(int(data[1 + 2 * i]), int(data[2 + 2 * i])) for i in range(n)]
    print(''.join(color_points(n, pts)))


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] == "--test":   # quick self-test
        import random, time
        for t in range(2000):
            m = random.randint(1, 40)
            g = random.randint(1, 8)
            s = set()
            while len(s) < min(m, g * g):
                s.add((random.randint(0, g - 1), random.randint(0, g - 1)))
            p = list(s)
            assert check(p, color_points(len(p), p)), p
        print("2000 random tests passed")
        for name, p in [("single column", [(0, i) for i in range(20000)]),
                        ("random 20000", list({(random.randint(0, 300), random.randint(0, 300)) for _ in range(20000)}))]:
            t = time.time(); c = color_points(len(p), p)
            print(name, len(p), check(p, c), round(time.time() - t, 2), "s")
    else:
        main()
