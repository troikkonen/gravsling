# Gravsling

Slingshot a probe around real planets, moons, stars and black holes. Phone first, plays in any browser.

Live at https://gravsling.netlify.app

## What's here

- `public/index.html` is the whole game in one page. `public/assets/` has the planet pictures.
- `public/admin.html` is the private page for hiding or renaming shared levels. It asks for the admin key.
- `netlify/functions/levels.mjs` stores player-made levels and hands out 4-character codes like K7Q2.
  Before it gives out a code it replays the maker's saved winning shot, so every shared level can be beaten.
- `netlify/functions/admin.mjs` is what the admin page talks to.
- `netlify/shared/game.mjs` is the game's physics and level checks, made from the game's own code, so the server plays a level exactly the way the game does.
- `src/` holds the pieces the page is built from, and `tools/build.py` puts them together.

## Making changes

Edit the files in `src/`, then from the repo root run:

    python3 tools/build.py src .

That rebuilds `public/index.html` and `netlify/shared/game.mjs`. Don't edit those two by hand.

## Setup on Netlify

- Publish directory is `public`. Functions are in `netlify/functions`.
- Levels live in the Netlify Blobs store called `levels`.
- The environment variable `GRAVSLING_ADMIN_KEY` is the admin page's key. If it isn't set, the admin page says so and does nothing.

## Sharing

- Short code: Share gives a code, and anyone can type it in under Levels, then Play a code. Links look like `https://gravsling.netlify.app/?c=K7Q2`.
- Link backup: "Copy a link instead" packs the whole level into the link itself (`/#l=...`), so it works even if the code service is down.
