// Galaxy status in the site bar, from the portal's /api/status. Hidden if
// the portal can't be reached; the Account button shows only while the
// galaxy is up, as on the landing page.
(function () {
	"use strict";
	var STATUS_URL = "https://portal.swg-rebellion.com/api/status";
	var LABELS = { online: "Online", locked: "Staff only", loading: "Starting up", offline: "Offline", unknown: "Offline" };

	var pill = document.querySelector("[data-rb-pill]");
	var text = document.querySelector("[data-rb-text]");
	var portal = document.querySelector("[data-rb-portal]");
	if (!pill || !window.fetch) return;

	function render(s) {
		var state = s && LABELS[s.state] ? s.state : "offline";
		pill.className = "rb-pill is-" + (state === "unknown" ? "offline" : state);
		text.textContent = LABELS[state];
		pill.hidden = false;
		var up = state === "online" || state === "locked";
		portal.hidden = !up;
		if (up && s.portal) portal.href = s.portal.replace(/\/$/, "") + "/login";
	}
	function check() {
		fetch(STATUS_URL, { cache: "no-store", mode: "cors" })
			.then(function (r) { if (!r.ok) throw new Error(r.status); return r.json(); })
			.then(render, function () { render(null); });
	}
	check();
	setInterval(function () { if (!document.hidden) check(); }, 60000);
})();
