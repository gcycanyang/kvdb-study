import base64
import subprocess

EXE=r"D:\kvdb\cmake-build-release\kvcli.exe"
CWD=r"D:\kvdb"

class KvError(RuntimeError):
    pass

def _b64(s:str)->str:
    return base64.b64encode(s.encode("utf8")).decode("ascii")

def _unb64(s:str)->str:
    return base64.b64decode(s).decode("utf-8")

def _run(*args:str)->subprocess.CompletedProcess:
    return subprocess.run(
        [EXE,*args],
        capture_output=True,
        text=True,
        encoding="utf-8",
        timeout=5,
        cwd=CWD,
    )

def put(key:str, value:str)->None:
    r=_run("put", _b64(key),_b64(value))
    if r.returncode != 0:
        raise KvError(r.stderr.strip())
    return None

def get(key:str):
    r=_run("get", _b64(key))
    if r.returncode != 0:
        err=r.stderr.strip()
        if "key not found" in err:
            return None
        raise KvError(err)
    return _unb64(r.stdout[:-1])

def delete(key:str)->bool:
    r=_run("del", _b64(key))
    if r.returncode != 0:
        err=r.stderr.strip()
        if "key not found" in err:
            return False
        raise KvError(err)
    return True

def scan()->list[str]:
    r=_run("scan")
    if r.returncode != 0:
        raise KvError(r.stderr.strip())
    keys=[]
    for line in r.stdout.splitlines():
        try:
            keys.append(_unb64(line))
        except Exception:
            continue
    return  keys