# Animations

The library has 2,113 moves. All of them fit every body, and feet stay on the floor.

## Find a move

Open **Animate**.

![Finding a move](images/animate.jpg)

| | |
| --- | --- |
| 1 | The sections, see below |
| 2 | Search in plain words, such as `kick` or `sit down` |
| 3 | The kind of game, under **Games** |
| 4 | Press a name to play the move |
| 5 | Put it into your pack |
| 6 | Change it |
| 7 | Takes. The one you pick stays chosen |
| 8 | [Your own animations](#your-own-animations) |
| 9 | Export the whole list |

| Section | What is there |
| --- | --- |
| **All** | Every move by kind, and **My animations** |
| **Games** | What one kind of game needs, each move under a plain name such as Idle or Jump |
| **Packs** | Your own packs, and nine ready ones |
| **Face** | Twelve expressions |
| **Physics** | Soft body, hair, clothes, breathing and wind. You can also pull on the clothes |

### Ready packs

| Pack | Moves | Not in the library |
| --- | --- | --- |
| First person | 38 | 15 |
| Third person | 43 | 1 |
| Third person shooter | 41 | 10 |
| Fighting | 26 | 3 |
| Sword and magic | 37 | 3 |
| Stealth | 24 | 3 |
| Platformer | 32 | 2 |
| Survival and crafting | 36 | 2 |
| Townspeople | 32 | 0 |

The last column counts moves that such a game would want and that do not exist here. The editor names them. The first person moves have not been tried with a camera at the eyes.

### A pack of your own

Press **+** beside any move. Open the pack under **Packs**.

![A pack](images/pack.jpg)

1. **Packs** in the list on the left.
2. Save the pack as a file.
3. Export the character with these moves.

### In place or moving forward

![In place and moving forward](images/walk.jpg)

The same walk, exported in two ways. You choose on the export screen, under **Movement**.

- **In place** suits most games: your code moves the character. Move it as fast as the animation walks, or the feet slide. The speed is in the file, and `hero.speed('Walk')` reads it.
- **Moves forward** is for engines with root motion. Turn root motion on there, or the character jumps back each time the walk repeats.

## Edit an animation

Press **Edit** in the play bar, or the pencil beside a move. You work on a copy, so the original stays.

![The animation editor](images/animation-editor.jpg)

1. Drag along the timeline (1) to the moment that you want to change.
2. Drag a white dot on the body, or choose a part from the list (5) and turn it.
3. Press play (2) to look at it, then **Done** (11).

Your animation is under **All**, **My animations**.

| | |
| --- | --- |
| 1 | The timeline. Each diamond is a **key**, a moment with a fixed pose. Between keys the body moves by itself |
| 2 | Play. The arrows beside it jump from key to key |
| 3 | Add a key here. The bin removes it, and the lines show every part of the body |
| 4 | Body, hands or face |
| 5 | The part to turn |
| 6 | How far a change reaches |
| 7 | Keeps feet on their spot and above the floor, and hands out of the body |
| 8 | Copy a pose to another moment, or swap left and right |
| 9 | Length and speed, and whether the end runs into the start |
| 10 | Save the animation outside the browser |
| 11 | Finish |

- **A change reaches** decides how far a change goes: this key, the keys around it, or the whole move. Recorded moves have many keys, so **Around it** usually looks best.
- **Hands** has ready hand shapes and a slider for each finger. **Face** has expressions and mouth shapes.
- **Mirror** swaps left and right. **Copy** and **Paste** take a pose to another moment.
- **Slower** and **Faster** change the speed of the whole move.
- **Save as file** keeps the animation outside the browser.

## Your own animations

Press **New move** at the top of Animate.

| Choice | What it does |
| --- | --- |
| **Live camera** | The character copies you. You can record it |
| **From video or picture** | A video of up to 20 seconds becomes an animation, a picture becomes a pose |
| **Animation files** | Opens BVH, FBX, GLB, glTF, VRMA and AMASS files, one or thousands, also as a zip |
| **From scratch** | A standing person and an empty timeline |

Any two-legged skeleton works, for example from Mixamo, Unreal, 3ds Max or motion capture. The names of the bones do not have to match.

For video: one person, the whole body in view, even light and a camera that stands still. Fingers and face are not read, and hidden hands and feet are guessed.

All of this happens on your computer. Nothing is uploaded.

## Who made the moves

They come from the CMU motion capture database, Mesh2Motion, Microsoft Rocketbox, the HOLD dataset, and this project. [CREDITS.md](../CREDITS.md) has the details. The CMU data may be used in products such as games, but must not be sold on its own as animations.
