"""GET /api/status: whether the galaxy is up, for a landing page elsewhere.

Public, read-only and cached for a few seconds, so a busy landing page costs
the database one query every STATUS_CACHE_SECONDS. A landing page on another
host reads it from the browser; status_allow_origin in portal.cfg names that
page's origin (CORS).

The servers write their own state to the database: galaxy.status from the
ConnectionServer and config_process_list.status from each server (0 offline,
1 loading, 2 online, 3 locked). A server that crashes leaves its last state
behind, so with server_run_dir set (the run/ folder server.sh keeps pid
files in) a server whose process is gone counts as offline, whatever the
database says.
"""
import logging
import os
import threading
import time

import pymysql
from flask import Blueprint, current_app, jsonify, request

from .. import db

bp = Blueprint("status", __name__, url_prefix="/api")
log = logging.getLogger("mmoportal")

STATES = {0: "offline", 1: "loading", 2: "online", 3: "locked"}
CORE_SERVERS = ("connection", "login")

_cache_lock = threading.Lock()


def process_alive(run_dir, name):
    """True if server.sh's pid file for `name` names a running server."""
    try:
        with open(os.path.join(run_dir, f"{name}.pid")) as f:
            pid = int(f.read().strip())
        with open(f"/proc/{pid}/cmdline", "rb") as f:
            return b"Server" in f.read()
    except (OSError, ValueError):
        return False


def read_status(config):
    """The status document, read from the database (and pid files)."""
    galaxy = db.one(
        "SELECT name, status FROM {game}.galaxy WHERE galaxy_id = %s", config["STATUS_GALAXY_ID"])
    servers = db.all(
        "SELECT name, status FROM {game}.config_process_list WHERE active = 1 AND name <> 'unused' ORDER BY id")
    players = db.one("SELECT COUNT(*) AS n FROM {game}.account WHERE account_loggedin <> 0")["n"]

    run_dir = config["SERVER_RUN_DIR"]

    def state_of(name, status):
        if run_dir and not process_alive(run_dir, name):
            return "offline"
        return STATES.get(status, "offline")

    zones = [
        {"name": s["name"], "state": state_of(s["name"], s["status"])}
        for s in servers if s["name"] not in CORE_SERVERS + ("chat", "ping")
    ]

    state = STATES.get(galaxy["status"], "offline") if galaxy else "offline"
    if run_dir and not all(process_alive(run_dir, name) for name in CORE_SERVERS):
        state = "offline"
    if state == "online" and not any(z["state"] == "online" for z in zones):
        state = "loading"

    return {
        "galaxy": galaxy["name"] if galaxy else config["SITE_NAME"],
        "state": state,
        "players": players if state in ("online", "locked") else 0,
        "zones": zones,
        "portal": config["BASE_URL"],
        "registration": config["REGISTRATION_OPEN"],
        "checked_at": int(time.time()),
    }


@bp.route("/status")
def status():
    config = current_app.config
    ttl = config["STATUS_CACHE_SECONDS"]
    with _cache_lock:
        _cache = current_app.extensions.setdefault("mmoportal_status", {"at": 0.0, "body": None})
        body = _cache["body"]
        fresh = body is not None and time.monotonic() - _cache["at"] < ttl
    if not fresh:
        try:
            body = read_status(config)
        except pymysql.err.MySQLError as e:
            # Most likely an older install without the grants on galaxy and
            # config_process_list: run install.sh install again.
            log.warning("status: database error (%s); run portal/install.sh install to update grants", e)
            body = {"galaxy": config["SITE_NAME"], "state": "unknown", "players": 0, "zones": [],
                    "portal": config["BASE_URL"], "registration": config["REGISTRATION_OPEN"],
                    "checked_at": int(time.time())}
        with _cache_lock:
            _cache["at"], _cache["body"] = time.monotonic(), body

    response = jsonify(body)
    response.headers["Cache-Control"] = f"public, max-age={ttl}"
    origins = config["STATUS_ALLOW_ORIGINS"]
    origin = request.headers.get("Origin", "")
    if "*" in origins:
        response.headers["Access-Control-Allow-Origin"] = "*"
    elif origin in origins:
        response.headers["Access-Control-Allow-Origin"] = origin
        response.headers["Vary"] = "Origin"
    return response
