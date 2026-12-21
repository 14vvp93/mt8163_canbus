import runpy
import subprocess

frame = runpy.run_path("tools/diagnostics/raise-update.py")["frame"]
expected = [frame(bytes((i*37+seed*83+n)&255 for i in range(n))).hex()
            for n in range(1,201) for seed in range(4)]
actual = subprocess.check_output(["java","-cp","/tmp/bk-tests",
    "n12.mazda.canbus.N12UpdateTest","frames"], text=True).splitlines()
assert len(actual) == len(expected)
for i,(a,b) in enumerate(zip(actual,expected)):
    assert a == b, (i,a,b)
print("800 Python/Java TX frame vectors PASS")
