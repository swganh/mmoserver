"""Themes: portal.cfg's theme picks the stylesheet and icons."""
import pytest

from mmoportal import accounts, config, create_app


@pytest.fixture(autouse=True)
def no_database(monkeypatch):
    """These tests have no database: skip the ban sweep pages run."""
    monkeypatch.setattr(accounts, "lift_expired_bans", lambda: 0)


def _app(tmp_path, theme=None, home_url=""):
    cfg = tmp_path / "portal.cfg"
    cfg.write_text(
        "[portal]\n"
        f"secret_key = {'x' * 40}\n"
        + (f"theme = {theme}\n" if theme else "")
        + f"home_url = {home_url}\n"
    )
    app = create_app(str(cfg))
    app.config["TESTING"] = True
    return app


def _page(app):
    # The error page renders base.html without touching the database.
    return app.test_client().get("/no-such-page").get_data(as_text=True)


def test_default_theme(tmp_path):
    html = _page(_app(tmp_path))
    assert "/static/themes/default/portal.css" in html
    assert "favicon" not in html  # the default theme has no icons


def test_rebellion_theme_has_icons(tmp_path):
    app = _app(tmp_path, "rebellion")
    html = _page(app)
    assert "/static/themes/rebellion/portal.css" in html
    assert "/static/themes/rebellion/favicon.svg" in html
    assert "/static/themes/rebellion/apple-touch-icon.png" in html
    response = app.test_client().get("/favicon.ico")
    assert response.status_code == 200
    assert response.data[:4] == b"\x00\x00\x01\x00"  # an ICO file


def test_favicon_404_without_one(tmp_path):
    assert _app(tmp_path).test_client().get("/favicon.ico").status_code == 404


@pytest.mark.parametrize("theme", ["nope", "../rebellion", "rebellion/../default"])
def test_unknown_or_unsafe_theme_is_refused(tmp_path, theme):
    with pytest.raises(config.ConfigError):
        _app(tmp_path, theme)


def test_home_url(tmp_path):
    html = _page(_app(tmp_path, home_url="https://example.org"))
    assert 'href="https://example.org"' in html
    with pytest.raises(config.ConfigError):
        _app(tmp_path, home_url="javascript:alert(1)")
