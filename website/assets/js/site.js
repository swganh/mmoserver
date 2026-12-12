// Landing page: galaxy status, and sign-in buttons only while it's up.
(function () {
  "use strict";

  var cfg = window.REBELLION || {};
  var STATES = {
    online: { label: "Online", cls: "is-online" },
    locked: { label: "Staff only", cls: "is-locked" },
    loading: { label: "Starting up", cls: "is-loading" },
    offline: { label: "Offline", cls: "is-offline" },
    unknown: { label: "Offline", cls: "is-offline" },
  };

  function $all(sel) { return Array.prototype.slice.call(document.querySelectorAll(sel)); }
  function setHidden(sel, hidden) { $all(sel).forEach(function (el) { el.hidden = hidden; }); }
  function cap(s) { return s.charAt(0).toUpperCase() + s.slice(1); }

  // Static links from config.
  $all("[data-forum-link]").forEach(function (a) { a.href = cfg.forumUrl; });
  $all("[data-github-link]").forEach(function (a) { a.href = cfg.githubUrl; });
  $all("[data-forum-topic]").forEach(function (a) {
    a.href = cfg.forumUrl.replace(/\/?$/, "/") + "viewtopic.php?t=" + a.getAttribute("data-forum-topic");
  });
  if (cfg.offlineMessage) {
    $all("[data-offline-message]").forEach(function (p) { p.textContent = cfg.offlineMessage; });
  }

  function setPortal(url) {
    url = (url || cfg.portalUrl || "").replace(/\/$/, "");
    $all("[data-portal-link]").forEach(function (a) { a.href = url + a.getAttribute("data-portal-link"); });
    var host = "";
    try { host = new URL(url).host; } catch (e) { /* keep empty */ }
    $all("[data-portal-host]").forEach(function (el) { el.textContent = host; });
  }

  function render(status) {
    var state = (status && STATES[status.state]) ? status.state : "offline";
    var look = STATES[state];
    var up = state === "online" || state === "locked";

    $all("[data-status-pill]").forEach(function (pill) {
      pill.classList.remove("is-online", "is-locked", "is-loading", "is-offline");
      pill.classList.add(look.cls);
    });
    $all("[data-status-text]").forEach(function (el) { el.textContent = look.label; });
    $all("[data-galaxy-name]").forEach(function (el) { el.textContent = status && status.galaxy ? status.galaxy : ""; });

    // Sign in only makes sense while players can get in.
    setHidden("[data-when-online]", !up);
    setHidden("[data-when-offline]", up);
    setHidden("[data-when-registration]", !(up && status && status.registration));

    if (!up) return;
    setPortal(status.portal);

    var n = status.players || 0;
    $all("[data-players]").forEach(function (el) { el.textContent = n; });
    $all("[data-players-label]").forEach(function (el) { el.textContent = n === 1 ? "player" : "players"; });

    $all("[data-zones]").forEach(function (list) {
      list.textContent = "";
      (status.zones || []).forEach(function (z) {
        var li = document.createElement("li");
        li.className = "zone " + (STATES[z.state] || STATES.offline).cls;
        li.textContent = z.name === "yavin4" ? "Yavin IV" : cap(z.name);
        li.title = (STATES[z.state] || STATES.offline).label;
        list.appendChild(li);
      });
    });
  }

  var timer = null;
  function check() {
    if (!cfg.statusUrl || !window.fetch) { render(null); return; }
    var ctrl = window.AbortController ? new AbortController() : null;
    var abort = setTimeout(function () { if (ctrl) ctrl.abort(); }, 6000);
    fetch(cfg.statusUrl, { cache: "no-store", mode: "cors", signal: ctrl ? ctrl.signal : undefined })
      .then(function (r) { if (!r.ok) throw new Error(r.status); return r.json(); })
      .then(render)
      .catch(function () { render(null); })
      .then(function () { clearTimeout(abort); });
  }
  function schedule() {
    clearInterval(timer);
    timer = setInterval(function () { if (!document.hidden) check(); }, Math.max(10, cfg.refreshSeconds || 30) * 1000);
  }
  document.addEventListener("visibilitychange", function () { if (!document.hidden) check(); });

  setPortal(cfg.portalUrl);
  check();
  schedule();

  // Screenshots that aren't there yet show a placeholder tile.
  $all(".shot img").forEach(function (img) {
    function missing() { img.closest(".shot").classList.add("is-missing"); }
    if (img.complete && img.naturalWidth === 0) missing();
    img.addEventListener("error", missing);
  });

  // The header gets a background once you scroll.
  var nav = document.querySelector(".nav");
  function onScroll() { nav.classList.toggle("is-scrolled", window.scrollY > 8); }
  window.addEventListener("scroll", onScroll, { passive: true });
  onScroll();
})();
