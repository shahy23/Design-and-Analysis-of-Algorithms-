"""Run every test*.txt in this folder through your solution.

Usage:  python run_tests.py [path_to_solution.py]      (default: ../Task4.py, then Task4.py)

The expected output is the last part of the file name (test05_..._BWWBB.txt).
A solution may print a DIFFERENT but still valid colouring, so a file passes if
the output is valid (every row/column balanced); an exact match is also reported.
"""
import glob, os, subprocess, sys

def valid(pts, out):
    if len(out) != len(pts) or set(out) - set("BW"):
        return False
    lines = {}
    for (x, y), c in zip(pts, out):
        for key in (('r', y), ('c', x)):
            lines[key] = lines.get(key, 0) + (1 if c == 'B' else -1)
    return all(abs(v) <= 1 for v in lines.values())

here = os.path.dirname(os.path.abspath(__file__))
sol = sys.argv[1] if len(sys.argv) > 1 else next(
    (p for p in (os.path.join(here, "Task4.py"), os.path.join(here, "..", "Task4.py")) if os.path.exists(p)), "Task4.py")
files = sorted(glob.glob(os.path.join(here, "test*.txt")))
ok = exact = 0
for f in files:
    name = os.path.basename(f)
    expected = name[:-4].rsplit("_", 1)[1]
    data = open(f).read().split()
    n = int(data[0])
    pts = [(int(data[1 + 2*i]), int(data[2 + 2*i])) for i in range(n)]
    r = subprocess.run([sys.executable, sol], stdin=open(f), capture_output=True, text=True)
    out = r.stdout.strip()
    v = r.returncode == 0 and valid(pts, out)
    ok += v; exact += (out == expected)
    print(("PASS " if v else "FAIL ") + name + ("  (exact match)" if out == expected else f"  got {out!r}"))
print(f"\n{ok}/{len(files)} valid, {exact}/{len(files)} identical to the expected output")
