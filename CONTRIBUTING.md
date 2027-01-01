# Contributing

[How it works](docs/how-it-works.md) says what is where in the code, and [The human rig](docs/rig.md) explains the skeleton.

1. Run `npm start` and open http://localhost:8080.
2. Make your change. There is no build step for the editor: `site/` is what the browser loads.
3. If you changed something in `addons/` or `site/crayon-rig.js`, run `npm run addons`. It writes `site/addons.json`, which the editor hands out. Do the same after changing a data file in `site/`: it also writes the list of file sizes, `site/sizes.js`.
4. Run `npm test`.
5. Open a pull request that says what changed and what you tried it in.

For a bug, tell us the browser, the steps, and what you expected to see. A saved character file helps.

Only add work that you made yourself or that has a licence which allows it here. Name the source and the licence in `CREDITS.md`.

By contributing you agree that your code is under Apache 2.0 (GPL 3.0 or later for `addons/blender/`) and your art under CC BY 4.0.
