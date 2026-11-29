# Gravsling

[![License: MIT](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

Slingshot a probe around real planets, moons, stars and black holes. Phone first, plays in any browser.

Live at https://gravsling.stooplight.com (the older address, https://gravsling.netlify.app, still works)

## What's here

- `public/index.html` is the whole game in one page. `public/assets/` has the planet pictures.
- `public/admin.html` is the private page for hiding or renaming shared levels and for seeing visit counts. It asks for the admin key.
- `netlify/functions/levels.mjs` stores player-made levels and hands out 4-character codes like K7Q2.
  Before it gives out a code it replays the maker's saved winning shot, so every shared level can be beaten.
- `netlify/functions/admin.mjs` is what the admin page talks to.
- `netlify/functions/visit.mjs` counts visits. The game pings it once per browser session, and the admin page shows the totals for each web address (gravsling.stooplight.com and gravsling.netlify.app). `netlify/shared/visits.mjs` holds the counting. It keeps no IP address, cookie or ID.
- `netlify/shared/game.mjs` is the game's physics and level checks, made from the game's own code, so the server plays a level exactly the way the game does.
- `src/` holds the pieces the page is built from, and `tools/build.py` puts them together.

## Making changes

Edit the files in `src/`, then from the repo root run:

    python3 tools/build.py src .

That rebuilds `public/index.html` and `netlify/shared/game.mjs`. Don't edit those two by hand.

## Setup on Netlify

- Publish directory is `public`. Functions are in `netlify/functions`.
- Levels live in the Netlify Blobs store called `levels`. Visit counts live in the store called `visits`.
- The environment variable `GRAVSLING_ADMIN_KEY` is the admin page's key. If it isn't set, the admin page says so and does nothing.

## Sharing

- Short code: Share gives a code, and anyone can type it in under Levels, then Play a code. Links look like `https://gravsling.stooplight.com/?c=K7Q2`. Older `gravsling.netlify.app` links keep working.
- Link backup: "Copy a link instead" packs the whole level into the link itself (`/#l=...`), so it works even if the code service is down.

## License

MIT — see [LICENSE](LICENSE).

The MIT license covers the game itself. The planet pictures in `public/assets/` are made from outside maps, which keep their own terms:

- **CC0 1.0** (from the [CosmoScout VR](https://github.com/cosmoscout/cosmoscout-vr) project): Io, Titan, Triton, Ceres, Vesta and Charon (USGS Astrogeology Science Center), Ganymede (Hermes), Enceladus, Mimas and Pluto (NASA), and Miranda, Ariel and Titania (Paul Schenk / Lunar and Planetary Institute / USRA).
- **[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)** (from CosmoScout VR): Europa and Callisto (John van Vliet), and Saturn, Uranus and Neptune (Solar System Scope). Kepler-16b is made from the Saturn map, so the same terms apply to it.
- **three.js examples** (NASA-derived, distributed under [three.js](https://github.com/mrdoob/three.js)'s MIT license): Earth, its clouds, and the Moon, plus the two asteroid rocks made from the Moon map.
- **Planet Pixel Emporium** (via the [threex.planets](https://github.com/jeromeetienne/threex.planets) project): Mars, Jupiter, Venus, Mercury, the Sun and Saturn's rings, plus the black hole, the far stars and the two asteroid rocks made from the Sun and Mercury maps. These stay under [Planet Pixel Emporium](http://planetpixelemporium.com/planets.html)'s own terms and are not covered by the MIT license.
