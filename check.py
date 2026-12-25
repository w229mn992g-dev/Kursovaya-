"""Независимая проверка результата с помощью рациональных чисел."""
from fractions import Fraction as F
from pathlib import Path
from random import Random
import json, math, subprocess, os
exe = Path(__file__).with_name("calc.exe" if os.name == "nt" else "calc")
if not exe.exists():
    exe = exe.parent / "build" / exe.name
if not exe.exists():
    exe = exe.parent / "Release" / exe.name
def call(text, mode="--json"):
    return subprocess.run([str(exe), *([mode] if mode else [])],
        input=text, capture_output=True, encoding="utf8", timeout=5)
r = Random(2026)
keys = "sales opening closing overdue days target".split()
def test(v):
    s, b, e, o, d, t = v
    a = F(b+e,2)
    days = a*d/s
    exp = dict(average=a, turnover=s/a, dso=days, gap=a-F(s*t,d),
               share=F(o*100,e) if e else None, status=(days>t)-(days<t))
    p = call(json.dumps(dict(zip(keys,v))))
    assert p.returncode == 0, p
    got = json.loads(p.stdout)
    assert got.keys() == exp.keys()
    for k, x in exp.items():
        if x is None:
            assert got[k] is None
        else:
            assert math.isclose(got[k],float(x),rel_tol=1e-12,abs_tol=1e-12), (v,k,x,got)
for i in range(500):
    u = [100,10**6,10**12][i%3]
    e = r.randint(0,u)
    test([r.randint(1,u),r.randint(int(e==0),u),e,r.randint(0,e),
          r.randint(1,366),r.randint(1,365)])
print("500/500: числовые примеры")
j = json.dumps(dict(zip(keys,[100,20,0,0,30,3])))
bad = [j.replace("100",x) for x in ['"100"','1e2','1.5','01','null','true','-','9'*35,'[]','']]
bad += [j+"!",j[:-1],j.replace("sales","x"),j.replace("sales","days"),'{}','',j[:-1]+',"x":2}']
for b in bad:
    p=call(b)
    assert p.returncode==2 and json.loads(p.stdout)["error"]
print(len(bad), "ошибок формата JSON обработано")
for b in ["","abc\n","\n","20.5\n","1\n1\n","9"*40+"\n","100руб\n"]:
    p=call(b,"")
    assert p.returncode==2 and "Ошибка" in p.stderr
assert call("","--other").returncode==2
print("7/7: ошибочный консольный ввод, 1/1: неизвестный режим")
