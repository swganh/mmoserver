# SWG Rebellion forum style (phpBB 3.3)

`rebellion/` is a phpBB style that matches swg-rebellion.com and the
account portal: dark, amber accents, the site's own bar across the top
(Home, Story, What works, Forum) with the live galaxy status, and an
**Account** button while the galaxy is up.

It is a **child of prosilver**: it holds only what differs, and prosilver
(which every phpBB install keeps) supplies the rest. phpBB updates to
prosilver carry over without merging, unlike the current `swg_rebellion`
style, which is a modified copy of prosilver.

## Install

1. Upload the `rebellion` folder to `public_html/forum/styles/`, so you
   have `forum/styles/rebellion/style.cfg`.
2. ACP → **Customise** → **Styles** → **Install Styles**: install
   *SWG Rebellion Dark*. (The old style is already called "SWG Rebellion",
   and phpBB needs style names to be unique.)
3. ACP → **General** → **Board settings**: set **Default style** to
   SWG Rebellion Dark, and **Override user style** to Yes so everyone gets it.
4. ACP → **General** → **Purge the cache** (Run now), then reload the forum.

Keep the old `swg_rebellion` style installed until you're happy; switching
back is the same two settings.

## Worth changing in the ACP while you're there

- **Site description** (Board settings): it still says "an SWG-Source
  project".
- **Group colours** (Users and Groups → Manage groups): the default
  Administrators red (#AA0000) is hard to read on a dark page. Something
  like `FF6B6B` (red) or `FFD38A` (gold) works; Global moderators' green
  (`00AA00`) is fine as `3DDC97`.
- **Site home page URL** (Board settings): `https://swg-rebellion.com/`,
  so the logo goes home.

## What's in it

| File | What it does |
|---|---|
| `style.cfg` | Name, version, `parent = prosilver` |
| `theme/stylesheet.css` | Loads prosilver's stylesheet, then `rebellion.css` |
| `theme/rebellion.css` | The dark theme |
| `theme/rebellion.js` | Galaxy status in the site bar (from the portal's `/api/status`) |
| `theme/images/` | The logo, and forum/topic state icons drawn for a dark page |
| `template/event/overall_header_head_append.html` | Favicon and theme colour |
| `template/event/overall_header_body_before.html` | The site bar: edit its links here |
| `template/event/overall_footer_body_after.html` | Loads `rebellion.js` |

The status needs the portal to allow the forum's origin, which it does
when `allow_origin` in `portal.cfg` lists `https://swg-rebellion.com`
(the forum is on the same domain). If the portal can't be reached, the
status pill and the Account button stay hidden.

After changing a file, purge the cache in the ACP to see it.
