"""The forum's sign-in check: one account for the game, the portal and a
phpBB forum (the extension in portal/phpbb/).

The forum never sees the game database. It sends the username and password
a player typed, with the shared secret from [forum] in portal.cfg, and gets
back whether they are right and which game account they belong to. The
forum then signs the player in to a forum account linked to that game
account, creating it the first time.

    POST /api/forum/login   {"username", "password", "ip"}
        -> {"result": "ok", "account": {"id", "username", "email"}}
         | {"result": "wrong"}     wrong password or no such account
         | {"result": "banned"}    right password, banned account
         | {"result": "limited"}   too many failed attempts: wait
    GET  /api/forum/ping    -> {"ok": true}  (the forum's settings check)

Both need "Authorization: Bearer <shared_secret>"; without a secret in
portal.cfg the API is off (404).
"""
import hmac
import logging

from flask import Blueprint, abort, current_app, jsonify, request

from .. import accounts, auth_state, passwords

bp = Blueprint("forum_api", __name__, url_prefix="/api/forum")
log = logging.getLogger("mmoportal")


@bp.before_request
def check_secret():
    secret = current_app.config["FORUM_SECRET"]
    if not secret:
        abort(404)
    sent = request.headers.get("Authorization", "")
    if not hmac.compare_digest(sent.encode(), f"Bearer {secret}".encode()):
        log.warning("forum API: refused a request from %s with a wrong secret", auth_state.client_ip())
        abort(403)


@bp.route("/ping")
def ping():
    return jsonify(ok=True)


@bp.route("/login", methods=["POST"])
def login():
    body = request.get_json(silent=True) or {}
    username = str(body.get("username", "")).strip()[:64]
    password = str(body.get("password", ""))[:passwords.MAX_LENGTH * 4]
    # The player's address, as the forum saw it, so one player's failures
    # don't lock out everyone signing in through the forum.
    ip = str(body.get("ip", "") or auth_state.client_ip())[:45]

    if auth_state.limited("forum", username, ip=ip):
        return jsonify(result="limited")

    account = auth_state.find_account(username=username) if username else None
    right = rehash = False
    if account is None:
        passwords.check_nothing(password)
    else:
        right, rehash = passwords.check(account["account_password"], password)

    if not right:
        auth_state.record_attempt("forum", username, ip=ip)
        return jsonify(result="wrong")
    if auth_state.is_banned(account):
        return jsonify(result="banned")

    if rehash:
        accounts.store_rehash(account["account_id"], password)
    auth_state.clear_attempts("forum", username)
    return jsonify(result="ok", account={
        "id": account["account_id"],
        "username": account["account_username"],
        "email": account["account_email"] or "",
    })
