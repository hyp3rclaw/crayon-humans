# How it works

For people who want to read or change the code. The skeleton has [its own page](rig.md).

The editor is plain JavaScript modules in `site/`, with no framework and no build step. The browser loads the files as they are. [three.js](https://threejs.org) draws, and lies in `site/vendor/three`.

## Try a change

1. `npm start`
2. Change a file in `site/`.
3. Reload the page.
4. `npm test`

## Where things are

| Files in `site/` | Job |
| --- | --- |
| `index.html`, `ui/` | Markup, styles, icons, panels, the top bar and the export screen |
| `app.js` | Starts everything: state, panels, camera, light, loading, saving, export |
| `character.js`, `rig.js` | The body, its sliders and face shapes; the skeleton and the animation library |
| `solver.js`, `solverpool.js`, `bake.js`, `feet.js` | Keep feet on the floor and hands out of the body, for every body shape |
| `simwear.js`, `clothwork.js`, `cloth.wasm` | Clothes that move |
| `clothbake.js`, `clothfit.js` | Put the moving clothes into the download |
| `fabric.js`, `fabrics.js`, `tailor.js`, `cover.js` | Weaves, the cut of the clothes, and which skin they hide |
| `groom.js`, `strands.js`, `hairwork.js`, `comb.js` | Hair and beards |
| `make.js`, `maker.js`, `recipes.js`, `hang.js`, `armor.js` | Layers |
| `sculpt.js`, `sculptor.js`, `points.js`, `reference.js` | Sculpting |
| `photo.js`, `photofit.js` | A face from a photo |
| `anim.js`, `editor.js` | The animation editor |
| `motion.js`, `adopt.js`, `fitting.js` | Read animation files and put them on our skeleton |
| `guest.js` | Characters of your own |
| `live.js`, `take.js`, `see/` | Camera, video and pictures |
| `lod.js`, `formats.js`, `send.js` | Detail levels, file formats and the zip for each program |
| `ui/assets.js` | Splits a finished character into single assets |
| `labels.js` | One name for every single thing, see [scripting](scripting.md) |
| `safe.js` | Checks everything that comes from files and from the browser's storage |

Heavy work runs beside the page in web workers, so the editor stays usable.

## How a character is loaded

1. The body, small textures and a few animations: enough to show a person.
2. Sliders, face shapes, shoes and detail levels.
3. The mesh for the chosen detail, sharper skin, hair and moving clothes.

The data lies in `site/q`, `site/t`, `site/wear` and `site/fab`. Animations are loaded by kind, when somebody needs them.

## How an export is made

1. `app.js` prepares the clothes in full detail, also when the screen shows simpler ones to stay fast.
2. It builds one GLB with body, clothes, hair and the chosen animations.
3. `ui/assets.js` cuts single assets out of it, `formats.js` turns it into other formats, `send.js` packs it for a program.

Everything else comes from that one GLB. If a download is wrong, look at the GLB first.

## Add-ons

The sources are in `addons/`. The editor hands them out from `site/addons.json`, so run this after a change:

```
npm run addons
```

It also writes `site/sizes.js`, the list of file sizes that the loading bar uses.

Rules for add-ons:

- Never take a script from a downloaded zip. Allow file types by name, and refuse the rest.
- Scripts that a project needs come from the add-on's own folder.
- Write only inside the folder of that character.

## The cloth solver

`source/cloth.c` moves the clothes. The browser loads it as `site/cloth.wasm`, or as `site/cloth-plain.js` where WebAssembly is not available. You only need to build it after changing the C file:

```
npm run cloth
```

This needs `clang` with WebAssembly support, which the one from Apple does not have, and `wasm2js` from [Binaryen](https://github.com/WebAssembly/binaryen). [Emscripten](https://emscripten.org) brings both. If they are not in your path, name them: `CLANG=/path/to/clang WASM2JS=/path/to/wasm2js npm run cloth`.

Another version of clang gives slightly different files. In a test with a newer one, cloth ended up at most 1 cm from where it was before.

## The server

`serve.mjs` serves `site/` to your own computer only. It also sends rules that stop the page from talking to other addresses. To put the editor on a web server, any host for static files will do. Send the same `content-security-policy` header that `serve.mjs` sends.

## Tests

`npm test` takes a few seconds and needs nothing installed. It checks that all files can be read, that the add-ons are up to date, that the server gives out nothing else, that the cloth solver matches its source, that add-ons refuse a fake zip, and that links in the docs work. It does not look at the picture, so check that yourself in a browser.
