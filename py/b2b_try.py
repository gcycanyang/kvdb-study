from kvclient import put, get, KvError

put("user:name", "谷俊毅")
print("get:", get("user:name"))

print("missing:", get("no-such-key"))

put("msg", "第一行\n第二行 有空格")
print("msg:", repr(get("msg")))

put("emoji", "🚀")
print("emoji:", repr(get("emoji")))

try:
    put("", "x")
except KvError as e:
    print("expected error:", e)
