# SWG Rebellion landing page

A static site (HTML, CSS, a little JavaScript, no build step) for
swg-rebellion.com on ordinary web hosting such as cPanel. The game servers
and the account portal run on the game VM; this page only reads the
portal's status endpoint and links to the portal.

```
swg-rebellion.com          → cPanel: this site, and the forum at /forum
portal.swg-rebellion.com   → game VM: the portal (nginx + HTTPS), /api/status
login.swg-rebellion.com    → game VM: the address in testers' client login config
```

## What it does

- Shows whether the galaxy is **online**, **starting up**, **staff only** or
  **offline**, with the player count and each planet's state, checked every
  30 seconds while the page is open.
- Shows **Sign in** (and **Create an account**, if the portal allows it) only
  while the galaxy is up. Offline, it shows a message and a link to the forum
  instead.
- Sign in opens the portal itself (same tab), not a frame: see below.

## The forum and the portal

- `forum-style/` is a matching phpBB style for the forum; its README says
  how to install it.
- The portal (`portal/`) has the same look as its `rebellion` theme. In
  `portal.cfg`:

  ```ini
  [portal]
  theme = rebellion
  home_url = https://swg-rebellion.com
  ```
- One account for the game, the portal and the forum: the phpBB extension
  in `portal/phpbb/` (its README says how to set it up). The forum's
  Register link then goes to the portal.

## Settings

Everything to change is in `assets/js/config.js`: the status address, the
portal, forum and GitHub links, the offline message (e.g. the next test
session's time), and how often to check.

## Uploading to cPanel

1. Back up what's in `public_html` now (the old portal page is probably
   `index.php` or `index.html`). Leave `forum/` and `tracker/` alone.
2. Upload `index.html`, `favicon.ico`, `apple-touch-icon.png` and
   `assets/` to `public_html` (not `forum-style/`: see its README), with
   File Manager or FTP. Don't upload `README.md`.
3. If an old `index.php` is still there, rename it (e.g. `index-old.php`):
   some hosts serve `index.php` before `index.html`.
4. Open https://swg-rebellion.com and check it says Offline (until the
   portal's status endpoint is up) with no sign-in buttons.

## DNS (cPanel, Zone Editor)

Add two **A records** for the game VM's static IP:

| Name | Type | Value |
|---|---|---|
| `portal.swg-rebellion.com` | A | the VM's IP |
| `login.swg-rebellion.com` | A | the VM's IP |

## On the game VM

1. Install the portal (`portal/README.md`) and put nginx with HTTPS in front
   of it for `portal.swg-rebellion.com` (`portal/deploy/nginx.conf.example`,
   Let's Encrypt with certbot).
2. Run `sudo portal/install.sh install` again if the portal was installed
   before the status endpoint existed: it grants the portal's database user
   read access to the `galaxy` and `config_process_list` tables.
3. In `portal/portal.cfg`:

   ```ini
   [status]
   allow_origin = https://swg-rebellion.com,https://www.swg-rebellion.com
   server_run_dir = /home/<you>/mmoserver/build/linux-release/bin/run
   ```

   `server_run_dir` is where `server.sh` keeps its pid files. With it set, a
   crashed server shows as offline straight away instead of keeping its last
   state from the database.
4. `sudo systemctl restart mmoportal`, then check
   https://portal.swg-rebellion.com/api/status in a browser.

## Why sign-in isn't in a frame

The portal refuses to be shown inside another site's page
(`X-Frame-Options: DENY`, `frame-ancestors 'none'`). That's deliberate:

- **Trust.** In a frame, players can't see the address bar or the padlock
  for the page taking their password. Teaching players to type their
  password into a box whose source they can't check is what phishing sites
  rely on.
- **Clickjacking.** A frameable account page can be overlaid by a hostile
  page that tricks clicks (change email, delete...). Refusing frames closes
  that off entirely.
- **Cookies.** Browsers increasingly block or partition cookies inside
  frames, so sign-in can break in Safari and privacy-focused browsers.

So **Sign in** goes to `portal.swg-rebellion.com/login` in the same tab.
The step is smooth if the portal looks like this site, so restyling the
portal's `portal.css` to match is the better next step.

## Screenshots

Put pictures in `assets/img/screenshots/` as `01.jpg` to `04.jpg` (16:10 at
about 1600×1000 looks best; keep each under ~400 KB), and change the
captions in `index.html`. Until a picture is there, its tile shows "Screenshot
coming soon". For more, copy a `<figure class="shot">` line.

## The story

The "Our story" section in `index.html` is marked `EDIT ME`: it is written
from the forum posts and the project's history, and is yours to put in your
own words.
