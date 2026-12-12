"""GET /api/status, the landing page's view of the galaxy."""
import os

from mmoportal.views import status


def _galaxy_up(sql):
    sql("UPDATE {game}.galaxy SET status = 2")
    sql("UPDATE {game}.config_process_list SET status = 2 WHERE active = 1")


def test_offline_by_default(app):
    body = app.test_client().get("/api/status").get_json()
    assert body["galaxy"] == "Test Galaxy"
    assert body["state"] == "offline"
    assert body["players"] == 0
    assert body["portal"] == "http://portal.test"
    assert body["registration"] is True
    assert [z["name"] for z in body["zones"]] == ["tatooine", "tutorial"]


def test_online_with_players(app, sql, make_account):
    _galaxy_up(sql)
    account_id = make_account("player1")
    sql("UPDATE {game}.account SET account_loggedin = 2 WHERE account_id = %s", account_id)
    body = app.test_client().get("/api/status").get_json()
    assert body["state"] == "online"
    assert body["players"] == 1
    assert {z["state"] for z in body["zones"]} == {"online"}


def test_galaxy_up_but_no_zone_yet_is_loading(app, sql):
    sql("UPDATE {game}.galaxy SET status = 2")
    assert app.test_client().get("/api/status").get_json()["state"] == "loading"


def test_answer_is_cached(app, sql):
    client = app.test_client()
    assert client.get("/api/status").get_json()["state"] == "offline"
    _galaxy_up(sql)
    assert client.get("/api/status").get_json()["state"] == "offline"
    app.config["STATUS_CACHE_SECONDS"] = 0
    assert client.get("/api/status").get_json()["state"] == "online"


def test_cors_only_for_listed_origins(app):
    app.config["STATUS_ALLOW_ORIGINS"] = ["https://landing.test"]
    client = app.test_client()
    allowed = client.get("/api/status", headers={"Origin": "https://landing.test"})
    assert allowed.headers["Access-Control-Allow-Origin"] == "https://landing.test"
    other = client.get("/api/status", headers={"Origin": "https://evil.test"})
    assert "Access-Control-Allow-Origin" not in other.headers


def test_crashed_servers_count_as_offline(app, sql, tmp_path):
    """The database keeps a crashed server's last state; the pid files don't lie."""
    _galaxy_up(sql)
    app.config["SERVER_RUN_DIR"] = str(tmp_path)
    app.config["STATUS_CACHE_SECONDS"] = 0
    client = app.test_client()
    assert client.get("/api/status").get_json()["state"] == "offline"

    # This test's own process stands in for live servers: its cmdline has no
    # "Server", so fake that check instead of the pid lookup.
    for name in ("connection", "login", "tatooine"):
        (tmp_path / f"{name}.pid").write_text(str(os.getpid()))
    real = status.process_alive
    try:
        status.process_alive = lambda run_dir, name: os.path.exists(os.path.join(run_dir, f"{name}.pid"))
        body = client.get("/api/status").get_json()
    finally:
        status.process_alive = real
    assert body["state"] == "online"
    assert {z["name"]: z["state"] for z in body["zones"]} == {"tatooine": "online", "tutorial": "offline"}


def test_process_alive_reads_proc(tmp_path):
    (tmp_path / "x.pid").write_text("not a pid")
    assert not status.process_alive(str(tmp_path), "x")
    assert not status.process_alive(str(tmp_path), "missing")
