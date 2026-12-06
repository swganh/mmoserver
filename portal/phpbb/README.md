# One account for the game, the portal and a phpBB forum

`mmoserver/portalauth` is a phpBB 3.3 extension. With it, players sign in to
the forum with their **game account**. The forum asks the MMOServer portal
whether the username and password are right, over HTTPS with a shared
secret; it never touches the game database.

## How it works

- **Registering** happens on the portal. The forum's *Register* link and
  `ucp.php?mode=register` go there, as does *I forgot my password*.
- **First forum sign-in** with a game account creates the forum account,
  with the game account's name and email, and links the two.
- **Later sign-ins** check the password with the portal, so a password
  changed on the portal works on the forum straight away and the old one
  stops working. The forum keeps a copy of the last good password.
- **When the portal can't be reached** (the game server is switched off),
  the forum checks that copy instead, so players can still sign in.
- **Forum-only accounts**, such as the forum's own admin or members from
  before, keep signing in with their forum passwords.
- **An existing forum account with the same name** as a game account is
  joined to it only when its forum password is the same as the game
  password. That proves one person owns both, so nobody can take over a
  forum account by registering its name in the game. To join them, the
  owner sets the forum password to the game password in the User Control
  Panel and signs in again.
- **Banned game accounts** can't sign in to the forum (while the portal
  answers).
- **Changing the password** of a linked account in the forum's User Control
  Panel is refused with a link to the portal.

`mmoserver/portalauth/service/decider.php` has the rules in one place.

## Install

On the portal (`portal.cfg`), then restart it:

```ini
[forum]
shared_secret = <a long random string>
```

Make one with `python3 -c "import secrets; print(secrets.token_urlsafe(48))"`.

On the forum:

1. Copy `mmoserver/` (this folder's `mmoserver`, with `portalauth` inside)
   to the forum's `ext/` folder, so you have
   `forum/ext/mmoserver/portalauth/composer.json`.
2. ACP → **Customise** → **Manage extensions**: enable *MMOServer portal
   sign-in*.
3. ACP → **General** → **Client communication** → **Authentication**:
   1. Fill in **Portal address** (e.g. `https://portal.example.com`) and
      **Shared secret** under *MMOServer portal*, and press Submit with the
      method still on *Db*.
   2. Then select **Mmoserver** as the authentication method and Submit.
      phpBB checks that the portal answers first; if it doesn't, the board
      stays on its own sign-in and you see why.

Disabling the extension puts the board back on phpBB's own sign-in first,
so nobody is locked out.

## Tests

`php tests/run.php` checks the rules and the sign-in method without phpBB.
With a running portal it also checks the HTTP client:

```bash
PORTAL_URL=http://127.0.0.1:8080 PORTAL_SECRET=<shared_secret> PORTAL_USER=<a game account> PORTAL_PASSWORD=<its password> php tests/run.php
```

The extension hasn't been run inside a real phpBB yet: try it on a copy of
the forum, or at a quiet time with an admin signed in to the ACP in another
tab, before switching a live board over.
