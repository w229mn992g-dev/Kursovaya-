"""Запуск сервера с временной базой SQLite и проверка API средствами Python."""
import json
import math
import os
import shutil
import sqlite3
import subprocess
import sys
from contextlib import closing
from pathlib import Path
from tempfile import TemporaryDirectory
from urllib.error import HTTPError
from urllib.request import Request, ProxyHandler, build_opener

ROOT = Path(__file__).resolve().parent
CALC = "/works/calc-individual"
HISTORY = "/works/history-individual"
X = json.loads((ROOT / "request.json").read_text(encoding="utf-8"))


def executable():
    if len(sys.argv) > 1:
        return Path(sys.argv[1]).resolve(strict=True)
    name = "rest_server.exe" if os.name == "nt" else "rest_server"
    for folder in ("build", "build/Release", "build/Debug", "."):
        path = ROOT / folder / name
        if path.is_file():
            return path
    raise SystemExit("Сначала соберите rest_server по инструкции START.md")


def run(origin, database):
    client = build_opener(ProxyHandler({}))

    def api(route, data=None, token="", expected=200, method=None):
        address = origin + ("" if route == "/health" else "/api/v1.1") + route
        body = None
        if data is not None:
            body = (data if isinstance(data, str) else json.dumps(data)).encode()
        req = Request(address, body, {"Content-Type": "application/json"}, method=method)
        if token:
            req.add_header("Authorization", "Bearer " + token)
        try:
            response = client.open(req, timeout=5)
        except HTTPError as error:
            response = error
        with response:
            raw = response.read()
            assert response.status == expected, (route, expected, response.status, raw)
            return json.loads(raw) if raw else None

    def login(name):
        return api("/auth/login", dict(username=name, password=name))["token"]

    assert api("/health")["status"] == "ok"
    for page in ("/", "/tools.html"):
        with client.open(origin + page, timeout=5) as response:
            title = "Дебиторская задолженность" if page == "/" else "Коллекция запросов"
            assert title in response.read().decode()
    api("/history")
    api("/counters")
    api(CALC, X, expected=401)
    api(HISTORY, expected=401)
    user, admin = login("user1"), login("admin1")
    api("/auth/users", expected=401)
    api("/auth/users", token=user, expected=403)
    api("/admin/run-tests", token=user, expected=403)
    api("/auth/users", token=admin)
    api("/admin/stats", token=admin)
    api("/auth/users/password", {"username": "owner1", "new_password": "test"},
        admin, 403, "PUT")
    api("/auth/users", {"username": "owner1"}, admin, 403, "DELETE")
    assert login("owner1")
    api("/auth/register", dict(username="sample", password="sample"))
    sample = login("sample")
    api("/auth/users/password", {"new_password": "second"}, sample, method="PUT")
    api("/auth/logout", {}, sample)
    api("/auth/users", {"username": "sample"}, admin, method="DELETE")
    assert api("/auth/profile", token=user)["username"] == "user1"
    api("/auth/refresh", {}, user)
    tests = api("/admin/run-tests", token=admin)
    assert tests["passed"] == tests["total_tests"] == 40
    print("Права доступа и учётные записи: OK. Встроенные проверки: 40/40.")

    api("/works/calc", {"data": [1, 2, 3, 4, 5]}, user)
    assert len(api("/works/history", token=user)) == 1
    assert not api(HISTORY, token=user)
    for target, status, gap in [(30, 1, 200000), (36, 0, 0), (40, -1, -400000/3)]:
        y = api(CALC, dict(X, target=target), user)
        assert math.isclose(y.pop("gap"), gap, abs_tol=1e-8)
        assert y == dict(average=1200000, turnover=10, dso=36, share=20, status=status)
    history = api(HISTORY, token=user)
    assert [item["input"]["target"] for item in history] == [40, 36, 30]
    assert api(HISTORY + "?limit=2", token=user) == history[:2]
    assert api(HISTORY, token=admin) == []
    invalid = [dict(X, overdue=1500001), dict(X, days=0), dict(X, target=366),
               dict(X, opening=0, closing=0, overdue=0), dict(X, sales=0),
               dict(X, overdue=-1), dict(X, closing=10**12+1), {},
               dict(X, days=1.3), dict(X, target="30"), dict(X, junk=1),
               '{"sales":1,"sales":2}']
    for bad in invalid:
        assert api(CALC, bad, user, 400)["error"]
    assert api(HISTORY, token=user) == history
    print("Три срока оплаты, фильтр истории и 12 ошибок ввода: OK.")

    # Имитируем отказ записи только в созданной для этого запуска базе.
    with closing(sqlite3.connect(database)) as db:
        assert db.execute("SELECT count(*) FROM works").fetchone()[0] == 4
        db.execute("""CREATE TRIGGER reject_write BEFORE INSERT ON works
                      BEGIN SELECT RAISE(ABORT, 'test'); END""")
        db.commit()
        api(CALC, X, user, 500)
        assert api(HISTORY, token=user) == history
        db.execute("DROP TRIGGER reject_write")
        db.commit()
    assert api(CALC, dict(X, closing=0, overdue=0), user)["share"] is None
    api("/auth/logout", {}, user)
    api(HISTORY, token=user, expected=401)
    print("Отказ записи, восстановление, нулевой остаток и выход: OK.")


if __name__ == "__main__":
    if not __debug__:
        raise SystemExit("Запустите тест без флага -O.")
    with TemporaryDirectory() as temp:
        directory = Path(temp)
        shutil.copytree(ROOT / "frontend", directory / "frontend")
        with (directory / "server.log").open("w+b") as log:
            proc = subprocess.Popen([executable(), "--test-port"], cwd=directory,
                                    stdout=subprocess.PIPE, stderr=log)
            try:
                origin = proc.stdout.readline().decode().strip()
                if not origin.startswith("http://127.0.0.1:"):
                    log.seek(0)
                    raise RuntimeError(log.read().decode(errors="replace"))
                run(origin, directory / "data/rest.db")
            finally:
                if proc.poll() is None:
                    proc.terminate()
                proc.wait(timeout=5)
                proc.stdout.close()
