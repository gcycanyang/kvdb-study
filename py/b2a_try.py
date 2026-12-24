import os
import subprocess

EXE = r"D:\kvdb\cmake-build-release\kvcli.exe"
CWD = r"D:\kvdb"

print("current cwd:", os.getcwd())


def call(*args):
    return subprocess.run(
        [EXE, *args],
        capture_output=True,
        text=True,
        encoding="utf-8",
        timeout=5,
        cwd=CWD,
    )


r = call("put", "name", "gujunyi")
print("put:", r.returncode, repr(r.stdout), repr(r.stderr))

r = call("get", "name")
print("get:", r.returncode, repr(r.stdout), repr(r.stderr))

r = call("put", "city", "新乡")
print("put city:", r.returncode, repr(r.stdout), repr(r.stderr))

r = call("get", "city")
print("get city:", r.returncode, repr(r.stdout), repr(r.stderr))


r = call("put", "sp", "hello world")
print("put sp:", r.returncode, repr(r.stderr))
r = call("get", "sp")
print("get sp:", r.returncode, repr(r.stdout))

r = call("put", "nl", "line1\nline2")
print("put nl:", r.returncode, repr(r.stderr))
r = call("get", "nl")
print("get nl:", r.returncode, repr(r.stdout))
