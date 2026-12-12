"""/api/forum: the forum's sign-in check against game accounts."""
import hashlib

import pytest

SECRET = "s" * 40
AUTH = {"Authorization": f"Bearer {SECRET}"}


@pytest.fixture
def api(app):
    app.config["FORUM_SECRET"] = SECRET
    return app.test_client()


def test_off_without_a_secret(app):
    assert app.test_client().get("/api/forum/ping", headers=AUTH).status_code == 404


def test_wrong_secret_is_refused(api):
    assert api.get("/api/forum/ping").status_code == 403
    assert api.get("/api/forum/ping", headers={"Authorization": "Bearer nope"}).status_code == 403
    assert api.get("/api/forum/ping", headers=AUTH).get_json() == {"ok": True}


def test_right_password(api, make_account):
    account_id = make_account("player1", email="p1@example.com")
    body = api.post("/api/forum/login", json={"username": "player1", "password": "password123"},
                    headers=AUTH).get_json()
    assert body == {"result": "ok", "account": {"id": account_id, "username": "player1", "email": "p1@example.com"}}


def test_no_csrf_token_needed_but_secret_is(api, make_account):
    make_account("player1")
    response = api.post("/api/forum/login", json={"username": "player1", "password": "password123"})
    assert response.status_code == 403


def test_wrong_password_and_unknown_user_look_the_same(api, make_account):
    make_account("player1")
    wrong = api.post("/api/forum/login", json={"username": "player1", "password": "nope"}, headers=AUTH)
    unknown = api.post("/api/forum/login", json={"username": "nobody", "password": "nope"}, headers=AUTH)
    assert wrong.get_json() == unknown.get_json() == {"result": "wrong"}


def test_banned_only_with_the_right_password(api, make_account, sql):
    make_account("player1")
    sql("UPDATE {game}.account SET account_banned = 1 WHERE account_username = 'player1'")
    login = lambda pw: api.post("/api/forum/login", json={"username": "player1", "password": pw},
                                headers=AUTH).get_json()["result"]
    assert login("nope") == "wrong"
    assert login("password123") == "banned"


def test_limited_per_player_address(api, make_account):
    make_account("player1")
    for _ in range(8):
        api.post("/api/forum/login", json={"username": "player1", "password": "nope", "ip": "10.0.0.1"},
                 headers=AUTH)
    blocked = api.post("/api/forum/login", json={"username": "player1", "password": "password123",
                                                 "ip": "10.0.0.1"}, headers=AUTH)
    assert blocked.get_json() == {"result": "limited"}
    # Someone else signing in through the same forum is not held up.
    make_account("player2")
    other = api.post("/api/forum/login", json={"username": "player2", "password": "password123",
                                               "ip": "10.0.0.2"}, headers=AUTH)
    assert other.get_json()["result"] == "ok"


def test_old_sha1_password_is_upgraded(api, make_account, sql):
    make_account("player1")
    sql("UPDATE {game}.account SET account_password = %s WHERE account_username = 'player1'",
        hashlib.sha1(b"oldpass").hexdigest())
    body = api.post("/api/forum/login", json={"username": "player1", "password": "oldpass"},
                    headers=AUTH).get_json()
    assert body["result"] == "ok"
    stored = sql("SELECT account_password FROM {game}.account WHERE account_username = 'player1'")
    assert stored[0]["account_password"].startswith("$argon2id$")


def test_short_secret_refused_at_start(tmp_path):
    from mmoportal import config
    with pytest.raises(config.ConfigError):
        config.validate({"SECRET_KEY": "x" * 40, "GAME_DB": "g", "PORTAL_DB": "p",
                         "SMTP_SECURITY": "none", "FORUM_SECRET": "short"})
