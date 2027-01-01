# Export

Press **Export** at the top.

**Animations**, **Options**, **Send to a program** and **More** are folded. Press a name to open it. The picture shows the screen closed, and with the folds open.

![The export screen](images/export.jpg)

| | |
| --- | --- |
| 1 | The name of the character and its files |
| 2 | The [file type](#file-types) |
| 3 | The whole character at one detail level, without animations |
| 4 | The detail level of every file on this screen |
| 5 | One asset alone. Press the line to download it |
| 6 | Character and animations in one file |
| 7 | Which animations to put in |
| 8 | [In place or moving forward](animations.md#in-place-or-moving-forward) |
| 9 | Only the animations |
| 10 | [Options](#options) |
| 11, 15 | [Send it to a program](#sending-to-a-program): press the name |
| 12, 13 | Once for each program: its add-on |
| 14 | A text for an AI agent that works in your project |
| 16 | All four detail levels in one zip |

## What to download

| You want | Press |
| --- | --- |
| The whole character at one detail level | The level beside **Detail**, then **Whole character** |
| One part, such as only the hair | The level beside **Detail**, then the line of that part |
| The character with its animations in one file | **Download all** at the bottom |
| All four levels, for an engine that switches by distance | **All four detail levels**, under **More** |
| Only the animations | Choose them under **Animations**, then **Download animations** |
| The character straight in your program | **Send to a program** |

### Detail levels

![The four detail levels](images/lods.jpg)

LOD means level of detail. The further away a character is, the fewer triangles you need, and the more characters fit on the screen. Look at the wires on the right half of each picture.

| Level | For | Triangles, Kai in a hoodie | GLB |
| --- | --- | --- | --- |
| LOD 0 | Close-ups | 202,000 | 27 MB |
| LOD 1 | Normal play | 87,000 | 19 MB |
| LOD 2 | Middle distance | 38,000 | 5 MB |
| LOD 3 | Crowds | 12,000 | 1.5 MB |

Other clothes and hair give other numbers. The screen shows them for your character.

### Single assets

![The single assets](images/assets.jpg)

Single assets share one skeleton, so they fit together again. The gaps in the body are on purpose: skin under clothes is left out, so that it never shows through. The body therefore fits that outfit only.

## Options

- **In place** or **Moves forward**, under **Animations**: with **In place** the character walks on the spot and your game moves it. That suits most games. **Moves forward** puts the way on the bone `root`, for engines that use root motion.
- **Moving clothes**, under **Animations**: records the moving cloth into the file.
- **Clothes**: textures of 2K, or 4K for close-ups, which adds about 10 MB.
- **52 face shapes**: lets the face move in your program.

## File types

| Type | Good for | Left out |
| --- | --- | --- |
| GLB | One file with everything. Most engines and web viewers | |
| FBX | Maya, 3ds Max, Cinema 4D, MotionBuilder and most engines | |
| USDZ | Maya, Houdini, Omniverse and Apple devices | |
| glTF | Like GLB, with the pictures beside it | |
| VRM | Avatar apps that read VRM 1.0. Whole characters only | Animations |
| BVH | Only the movement, one file for each animation | Shape and clothes |
| OBJ | Shape and pictures | Bones, animations, face shapes |
| STL | 3D printing, in millimetres | Bones, animations, colours |
| PLY | Shape only, for scan tools | Bones, animations, colours |

## Sending to a program

A web page cannot reach into another program. So **Send to a program** saves a zip named `crayon_<name>_<program>.zip` in your Downloads folder, and an add-on in the program finds it there. It asks before it brings the character in, and says so when that replaces a character of the same name. Say yes only if you just sent it yourself. The [tutorial](tutorial.md#other-programs) has the steps for each program.

**Copy for your agent**, under **Set up**, is a text for an AI agent that works in your project. It tells the agent how to bring the character in.

The add-ons take models, pictures and data out of a zip. They never take scripts, settings or instructions for agents from it. What a project needs of that comes with the add-on itself.

If you bring a zip in by hand, copy only the model (`.glb` or `.fbx`) and the folder `textures` into your project. Do not run anything from a zip that someone else sent you.

### What is in the zip

| File | What it is |
| --- | --- |
| The model | `.glb`, or `.fbx` for Unity and Unreal, one for each level |
| `crayon.json` | Height, the animations with their speeds, and which bone is which |
| `rig/` | How to pose and animate the character, see [below](#pose-and-animate-a-download). For Unity and Unreal without the tool, which reads GLB only |
| `AGENTS.md` | Steps by hand and by script, to read. The add-ons leave it in the zip |
| `README.txt` | Credits and licences for what is in this file. Keep it |

## In your own code

```js
import { loadCharacter } from './characters/Rowan/crayon-character.js';

const hero = await loadCharacter('characters/Rowan/');
scene.add(hero.object);
```

| Call | What it does |
| --- | --- |
| `hero.names` | The names of the animations |
| `hero.play('Walk')` | Plays one and fades from the one before |
| `hero.play('Jump', { then: 'Idle' })` | Plays once, then goes on with another |
| `hero.speed('Walk')` | Metres a second |
| `hero.face('jawOpen', 0.5)` | Moves one of the 52 face shapes |
| `await hero.addAnimations('dance.fbx')` | Adds a BVH, FBX, GLB or glTF animation of another skeleton |
| `hero.update(dt, camera)` | Call it in every frame. With a camera it also switches detail levels |

A complete page is in [`examples/threejs/index.html`](../examples/threejs/index.html).

## What is in the model

- Metres, Y is up, the character faces +Z. The FBX is in centimetres.
- Bones have the names of the Unreal mannequin, such as `pelvis`, `spine_01` and `upperarm_l`.
- Animations that repeat end in `_loop`.
- [Helper bones](rig.md#helper-bones) keep knees, elbows and wrists full.

[The human rig](rig.md) shows every bone, the joint angles and the face shapes.

## Pose and animate a download

Each GLB download for a program has a tool in `rig/` that needs only Node.js:

```
cd public/characters/Rowan/rig
node crayon-rig.mjs list ../Rowan.glb
node crayon-rig.mjs look ../Rowan.glb --clip Walk --t 0.2 --out walk.png
node crayon-rig.mjs check ../Rowan.glb
```

`check` says that the feet slide in a walk or run that was exported **In place**. That is expected: they stop sliding when your game moves the character at the speed of the animation.

It also writes new animations from a small JSON file. This one waves:

```json
{ "name": "Wave", "seconds": 2, "loop": true, "stand": true,
  "plant": [{ "foot": "l", "from": 0, "to": 2 }, { "foot": "r", "from": 0, "to": 2 }],
  "keys": [
    { "t": 0,   "pose": { "thigh": { "lift": 5, "toward": 90 } } },
    { "t": 0.5, "pose": { "arm_r": { "lift": 80, "toward": 70, "forearm": "up" }, "elbow_r": 100, "wrist_r": { "roll_palm_up": -70 }, "hand_r": "open" } },
    { "t": 0.8, "pose": { "elbow_r": 75 } },
    { "t": 1.1, "pose": { "elbow_r": 105 } },
    { "t": 1.4, "pose": { "elbow_r": 75 } } ] }
```

```
node crayon-rig.mjs make ../Rowan.glb wave.json --out ../Rowan-wave.glb
```

[The human rig](rig.md#joint-angles) shows the controls in pictures. The full guide is [RIG.md](../addons/rig/RIG.md).

## What has been tested

| Program | State |
| --- | --- |
| Three.js, in Chrome | Works, with the page from the tutorial |
| Blender 5.2 | The add-on installs and brings a character in, run by script |
| Godot 4.4 | The add-on brings a character in and makes the scene, run by script |
| Unity | The add-on has never run in Unity |
| Unreal | The add-on has never run in Unreal |

If you try one of the last two, please tell us what you see.
