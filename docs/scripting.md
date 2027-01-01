# Control the editor with code

Everything in the editor can be done with JavaScript: from the browser console, from a test, or by an AI agent that controls a browser. Every example on this page was run in the editor.

Open http://localhost:8080 and wait until the character is there:

```js
await builder.ready();
builder.status;   // { state, person, body, outfit, ... }
```

Send calls one after the other, each with `await`.

## One name for everything

Every bone, slider, garment, move and button has a label: `kind:name`. Look it up, then use it.

```js
await builder.labels('left wrist');     // the best match first
await builder.labels('jog', 'move');    // only one kind
```

```js
await builder.do('person:Survivor-male');
await builder.do('body:Body_Muscle', 0.3);
await builder.do('face:nose_hump', 0.5);
await builder.do('top:tee');
await builder.do('bottom:cargos');
await builder.do('paint:lip_color', '#a4574f');
await builder.do('mood:soft-smile');
await builder.do('move:kick-front');
await builder.do('slider:position-in-the-animation', 0.55);
```

`builder.do()` answers when the result is on the screen. If something was not done as written, the answer has `notes`. A label that does not exist gives an error that names the closest ones.

| Kind | Number | Example | What `do` does |
| --- | --- | --- | --- |
| `person` | 8 | `person:Survivor-male` | Changes to them |
| `body` | 68 | `body:Body_Muscle` | Sets a slider, -1 to 1 |
| `face` | 132 | `face:nose_hump` | Sets a detail, -1 to 1. `[left, right]` for pairs |
| `paint` | 36 | `paint:freckles` | Sets a value or a colour |
| `top`, `bottom`, `shoes` | 11, 12, 5 | `top:tee` | Puts it on |
| `fabric`, `print` | 20, 18 | `fabric:denim` | Puts it on |
| `hair`, `beard`, `haircolor` | 5, 6, 6 | `hair:short` | Puts it on |
| `skin`, `eyes` | 4, 6 | `skin:tan` | Puts it on |
| `move` | 2,113 | `move:jog` | Plays it |
| `gamemove`, `set` | 200, 9 | `gamemove:jump` | Plays it, opens the list |
| `mood`, `pose` | 12, 8 | `mood:smile` | Shows it |
| `view` | 3 | `view:face` | Moves the camera |
| `bone`, `joint`, `place`, `shape` | 184, 60, 141, 52 | `bone:hand_r` | For looking up names |
| `button`, `slider` | those on the screen | `button:export` | Presses or sets it |

To see the names on the character, open **View** and turn on **Labels**.

## Take a picture

```js
const picture = await CrayonSculpt.pictures(['front', 'side', 'quarter']);
picture.toDataURL('image/jpeg', 0.85);
```

Other views are `back`, `face`, `face34`, `profile` and `eyes`. A call without an error does not mean that it looks right, so take pictures and look.

## Body and face

```js
const shaped = await CrayonSculpt.apply({
  sliders: { Body_Muscle: 0.4 },
  detail: { nose_hump: 0.5, biceps: [0.4, 0.2] },
  paint: { freckles: 0.6 },
  strokes: [{ tool: 'build', at: 'chin', r: 2, k: 0.6, times: 4 }],
  look: { tone: 'tan', beard: 'short' }
});
shaped.notes;
await CrayonSculpt.state();
await CrayonSculpt.undo();
```

Values are absolute: the same script twice changes nothing more. `await CrayonSculpt.guide()` returns every slider, detail and place in words.

## Armour, capes and other layers

```js
const made = await CrayonMake.apply({
  reset: true,
  pieces: [
    { kind: 'chest', mat: 'dark' },
    { kind: 'cape', col: '#1f4f9a', long: 125, hem: 'ragged' }
  ]
});
made.notes;
const file = await CrayonMake.save();       // plain data, keep it as JSON
await CrayonMake.open(file);
await CrayonMake.apply({ reset: true });    // takes everything off
```

`await CrayonMake.guide()` returns every kind of piece with its numbers and limits.

## Animations

```js
const found = await CrayonMoves.search('kick');
found.animations[0];                        // { id, name, category, repeats, seconds }
await CrayonMoves.sets();                   // the nine sets, and what each is missing
await CrayonMoves.play('kick-front');
```

Change a move with words and numbers. It makes a copy, so the original stays:

```js
const own = await CrayonMoves.change({
  move: 'Wave hello',
  name: 'Tired wave',
  speed: 0.8,
  changes: [
    { part: 'bone:hand_l', up: 8 },           // centimetres, over the whole move
    { part: 'bone:head', bend: 10 },          // degrees
    { part: 'bone:hand_r', shape: 'Fist' },
    { face: 'Smile', from: 0.5, to: 1.2 }     // seconds
  ]
});
own.changed;
own.notes;                                    // what could not be reached
await CrayonMoves.stop(1.2);                  // hold the move at that second
const text = await CrayonMoves.file(own.id);  // a file to keep
await CrayonMoves.load(text);
```

| Word | What it does |
| --- | --- |
| `up`, `down`, `left`, `right`, `forward`, `back` | Moves the part, in centimetres |
| `bend`, `twist`, `tilt` | Turns the part, in degrees |
| `shape` | For hands: Relaxed, Open, Fist, Point, Peace, Thumb up, Grip, Pinch, Rock or Claw |
| `face` | An expression by its name |
| `from`, `to`, `fade` | When the change counts, in seconds |

## Your own character

`CrayonCharacter.open(file)` takes a `File`: FBX, GLB, VRM or a zip with textures. After that every move plays on it. `CrayonCharacter.match({ ... })` corrects a joint, `CrayonCharacter.back()` returns to the built-in person, and `CrayonCharacter.limits()` says what works.

## From a script outside the browser

With [Playwright](https://playwright.dev) installed in a project of your own, and the editor running:

```js
import { chromium } from 'playwright';
import fs from 'node:fs';

const browser = await chromium.launch();
const page = await browser.newPage();
await page.goto('http://localhost:8080');
await page.evaluate(() => builder.ready());
await page.evaluate(() => builder.do('move:kick-front'));
const data = await page.evaluate(async () => (await CrayonSculpt.pictures(['front', 'side'])).toDataURL('image/jpeg', 0.85));
fs.writeFileSync('look.jpg', Buffer.from(data.split(',')[1], 'base64'));
await browser.close();
```

## Working with an AI agent

An agent that works in this folder finds [AGENTS.md](../AGENTS.md) by itself. Give any other agent this page and [RIG.md](../addons/rig/RIG.md). Ask it to look at pictures after every change. Some things to say:

> Start the editor with npm start and read docs/scripting.md. Then show me Cole doing a front kick, from three sides.

> Make a knight in dark iron with a torn blue cape, let him walk, and check that nothing pokes through the cape.
