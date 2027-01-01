# The rig, for people and AI agents who make poses and animations

Everything here works on the `.glb` files of this character. Node 18 is enough, nothing has to be installed.

```
node crayon-rig.mjs describe ../NAME.glb                         every control and hand shape in plain words, --bones the bones
node crayon-rig.mjs list ../NAME.glb                             the animations in the file
node crayon-rig.mjs read ../NAME.glb --clip Walk --t 0.5         a pose in numbers. With --places: where every joint is, in metres
node crayon-rig.mjs make ../NAME.glb wave.json --t 0.5 --look a.png   tries one moment and makes its picture, the file stays as it is
node crayon-rig.mjs make ../NAME.glb wave.json --out ../new.glb  a new animation, checked while it is made
node crayon-rig.mjs look ../new.glb --clip Wave --out wave.png   a picture from three sides
node crayon-rig.mjs check ../new.glb                             what is wrong, where, and how to fix it
```

## How to work

1. Write the key poses with the controls below.
2. `make` it. It says what is wrong, when, and what to change: places that are not reached, joints past their limit, feet that slide or hang in the air, a figure that would fall over, anything under the floor or inside the body, jumps.
3. `look` at two or three moments. `--view hand_r` shows the palm, the side of the thumb and the back of the hand, `--view foot_l` a foot. Things the hands hold belong in the picture, see `show` below. A list without faults does not mean that the pose says what you want.
4. Change the numbers and make it again. The same name replaces the old one, also one that came with the character, and `make` says so.

To fix an animation that exists: `check` it, then `edit` only the time and the control that are wrong. `read --keys 8` turns a whole move into keys you can change.

## What the numbers mean

Metres and degrees. Y is up, the character faces +Z, **its own left is +X** and has `_l`. Angles count from standing straight with hanging arms and palms to the thighs. The pose in the file is another one (an A pose with bent elbows), so never count from that.

| Control | Numbers |
| --- | --- |
| `hips` | `up`, `forward`, `left` in metres; `tilt_forward`, `lean_left`, `turn_left`. `up: -0.45` sits on a chair |
| `spine` | `bend_forward`, `lean_left`, `turn_left` for all five bones together |
| `head` | `nod_down`, `tilt_left`, `turn_left` |
| `arm_l`, `arm_r` | `lift` 0 hangs, 90 level, 180 up. `toward` 0 front, 90 out to its side, -40 across the chest. `forearm: "up"` (or front, in, out, down, back) says where a bent forearm goes; as a number that is `turn_in` |
| `elbow_l` | 0 straight, 90 a right angle, up to 146 |
| `wrist_l` | `bend_to_palm`, `side_to_thumb`, `roll_palm_up` (0 thumb on top, 90 palm up, -80 palm down) |
| `hand_l` | a shape by name, or `index`, `middle`, `ring`, `pinky` from 0 straight to 1 closed, or three angles `[base, middle, tip]`; `thumb` -1.1 out to the side, 0 at ease, 1 closed; `thumb_across` 1 opposite the fingers; `spread` 0 to 1 |
| `shoulder_l` | `up`, `forward`. Leave it out: it follows the arm |
| `thigh_l` | Counts from the pelvis: with `tilt_forward` 20, `lift` 20 hangs. `lift` 0 stands, 90 as on a chair. `toward` 0 front, 90 out. `turn_out`, or `shin: "down"` |
| `knee_l` | 0 straight, up to 150 |
| `foot_l`, `toes_l` | `toes_up`, `turn_out`, `roll_out`; `up` |

Without `_l` or `_r` a control sets both sides. Hand shapes: relaxed, open, flat, spread, fist, point, peace, thumb_up, ok (thumb and index touch), pinch, rock, love (thumb, index and little finger out), claw, grip_bar (3 cm thick), grip_can (4), cup (6), pistol, phone, floor (pressed flat on something).

## A move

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

- Every key starts from the key before it. The first starts from standing; `"from": "rest"` starts from the pose in the file.
- `stand` puts the lowest foot, knee or seat on the floor in every picture. It sets the height by itself: `hips.up` is not used then. Leave `stand` out for sitting on a chair and for jumps, and set `hips.up` yourself.
- `plant` holds a foot still from one time to another, however the hips move. When the body turns more than 15 degrees the foot turns along on its ball (`"turn": false` holds it). It is caught and let go over 0.1 s (`"ease": 0.2` for longer).
- A foot that goes somewhere else has to be lifted: give it a key half way with more `thigh_r.lift` and `knee_r`, or it is dragged over the floor.
- On one foot the body has to be over that foot: move `hips.left` about 0.2 to it before the other foot leaves the floor, and lean the body away from a high kick.
- `"ground": false` for one who hangs, climbs or flies. Climb on the spot: hands and feet that hold go down with the rungs, then up past them.
- `feel: "even"` keeps one speed, otherwise the move eases in and out of its turning points.
- Good timing: a wave swings in 0.3 s, a step takes 0.5 s, a punch goes out in 0.15 s and comes back in 0.3 s. Let the hips start before the hands.

The file gets the name `Wave_loop`, because Godot repeats what ends in `_loop`. `--clip Wave` finds it too.

## Reaching a place

`"reach": { "hand_r": { "to": ..., "palm": ..., "fingers": ..., "elbow": ... }, "foot_l": { "to": ..., "toes": ..., "sole": ..., "knee": ... } }`

- `to` is where the **wrist or ankle** goes: `[x, y, z]` in the room, or `{ "near": "knee_l", "by": [left, up, front] }`, metres from any bone or from nose, mouth, ear, chest, belly, hips, gun, and hip, knee, shoulder, elbow with `_l` or `_r`. `by` turns with the chest, near `head` with the head, near the hips and legs with the pelvis.
- `by` turns with the body. `"room": [left, up, front]` instead of `by` does not: use it for everything that aims to the front while the body stands sideways.
- `grip` instead of `to` brings **what the closed hand holds** to the place, not the wrist: a rung, a handle, a cup. `{ "near": "grip_r", "by": [to the thumb, to the fingertips, out of the palm] }` is a place on the thing in the right hand.
- `palm` and `sole` say which way they look, `fingers` and `toes` which way they point, `elbow` and `knee` which way they stick out: up, down, front, back, left, right, in, out, or `[x, y, z]`. All of these are ways in the room.
- Fingertips are 17 to 20 cm past the wrist. A foot flat on the floor has its ankle at 0.09, a flat hand its wrist at 0.04.
- Two flat hands that clap have their wrists at 0.02 left and right of the middle. A hand on a thigh or knee: 0.11 over the joint, a second hand on top 0.145.
- Feet are placed first, then hands. A reach holds for its key: give it again in the next key if the body moves in between.

A crouch on one knee with a hand flat on the floor. `stand` lets the right knee carry; the lift of the right thigh sets how low it goes:

```json
{ "name": "Crouch", "seconds": 2, "loop": true, "stand": true,
  "keys": [
    { "t": 0,
      "pose": { "hips": { "tilt_forward": 23, "forward": -0.3 }, "spine": { "bend_forward": 64, "lean_left": -15 }, "head": { "nod_down": -40 },
        "thigh_l": { "lift": 120 }, "thigh_r": { "lift": 65, "toward": 5 }, "knee_r": 142, "foot_r": { "toes_up": -45 },
        "arm_l": { "lift": 45, "toward": 110 }, "elbow_l": 50, "hand_r": "floor" },
      "reach": { "foot_l": { "to": [0.12, 0.09, 0.12], "toes": "front", "sole": "down" },
        "hand_r": { "to": [-0.22, 0.04, 0.08], "elbow": [-0.3, 0, -1], "palm": "down", "fingers": [0, -0.1, 1] } } } ] }
```

Two hands round a sword. The left hand holds on 9 cm below the right one. `show` draws sticks into the pictures of `look`, not into the file, so that you see whether the hands really hold it. Without `thick` it is as thick as the hand is closed:

```json
{ "name": "Sword guard", "seconds": 2, "loop": true, "stand": true,
  "show": [{ "from": { "near": "grip_r", "by": [-0.16, 0, 0] }, "to": { "near": "grip_r", "by": [0.8, 0, 0] } }],
  "keys": [
    { "t": 0,
      "pose": { "hips": { "turn_left": -25 }, "spine": { "bend_forward": 6, "turn_left": 10 }, "head": { "turn_left": 15 },
        "thigh_l": { "lift": 30, "toward": 15 }, "knee_l": 30, "thigh_r": { "lift": 15, "toward": 150 }, "knee_r": 12, "foot_r": { "toes_up": 15 }, "hand": "grip_bar" },
      "reach": { "hand_r": { "grip": { "near": "chest", "by": [0, -0.02, 0.36] }, "palm": "left", "fingers": [0, -0.5, 1], "elbow": [-0.6, -1, 0] },
        "hand_l": { "grip": { "near": "grip_r", "by": [-0.09, 0, 0] }, "palm": "right", "fingers": [0, -0.5, 1], "elbow": [0.6, -1, 0] } } },
    { "t": 1, "pose": { "spine": { "bend_forward": 9 } } } ] }
```

Sitting on a chair, hands on the thighs just behind the knees. -0.45 is the length of the thigh:

```json
{ "name": "Sit", "seconds": 3, "loop": true,
  "keys": [
    { "t": 0,
      "pose": { "hips": { "up": -0.45 }, "thigh": { "lift": 90, "toward": 8 }, "knee": 90, "spine": { "bend_forward": 6 }, "hand": "relaxed" },
      "reach": { "hand_l": { "to": { "near": "knee_l", "by": [0, 0.11, -0.09] }, "palm": "down", "fingers": "front" },
        "hand_r": { "to": { "near": "knee_r", "by": [0, 0.11, -0.09] }, "palm": "down", "fingers": "front" } } } ] }
```

## Holding a gun

`"hold"` in a key puts a rifle or a pistol into both hands and brings the eye behind the sights. Chest, shoulders, elbows, wrists, fingers and head are worked out. Do not build this from arms and reaches yourself.

```json
{ "name": "Raise and shoot", "seconds": 3, "stand": true, "plant": [{ "foot": "l" }, { "foot": "r" }],
  "keys": [
    { "t": 0, "hold": { "gun": "rifle", "at": "low", "aim": "front", "stance": "stand" } },
    { "t": 0.5, "hold": { "at": "aim" } },
    { "t": 1 }, { "t": 1.04, "hold": { "kick": 1 } }, { "t": 1.2 },
    { "t": 2, "hold": { "aim": [2.5, 0.4, 5] } },
    { "t": 3, "hold": { "at": "low", "aim": "front" } } ] }
```

- `at`: a rifle is held at `aim` (in the shoulder, eye behind the sights), `low` (in the shoulder, muzzle down), `high` (muzzle up beside the head), `hip`, `carry` (across the chest, muzzle down) or `port` (across the chest, muzzle up). A pistol at `aim`, `low` or `close` (at the chest).
- `aim`: front, left, up and so on, or a place in the room to shoot at, `[x, y, z]`. The chest turns up to 42 degrees from the hips. Further round, turn `hips.turn_left`, or give a stance.
- `stance`: `stand` or `kneel` sets the legs and turns the body to the aim. It counts for this key; the legs then stay until a later key moves them. Without a stance the legs are yours.
- The gun stays in the hands in all later keys, and a key names only what changes. Between two keys the left hand stays on the gun. `"hold": false` lets go.
- `kick`: 0 to 1, the push of a shot, for this key only. 0.04 s there, 0.15 s back.
- A key that says where the left hand is (`reach.hand_l`, `arm_l`, `hand_l`) takes it off the gun, for a new magazine or a bolt. `"near": "gun"` is a place on the gun, `by` [left, up, front] from the middle of its grip: `{ "grip": { "near": "gun", "by": [0, -0.06, 0.1] } }`. `"hands": 1` holds a pistol in one hand.
- `spine` or `head` in the same key count instead of what hold would do. `trigger: false` keeps the finger straight beside the guard; it is on the trigger at `aim` and `hip`.
- Your own model: `"gun": { "kind": "rifle", "stock": 0.27, "fore": 0.3, "sight": 0.15, "muzzle": 0.58 }`, metres from the middle of the grip back to the butt, forward to the left hand, up to the sights and forward to the end of the barrel.
- `make` prints where the gun belongs: a child of the bone `hand_r` with a place and a rotation that stay the same in every animation. They are also in the `extras` of the animation, under `gun`. `look` draws the gun as sticks.
- A walk or run with a gun: `edit` it with `{ "edits": [ { "hold": { "gun": "rifle", "at": "low" } } ] }`. The legs keep their movement.

## Changing a move

`node crayon-rig.mjs edit ../NAME.glb --clip Walk changes.json --as "Walk tired"`

```json
{ "edits": [ { "add": { "spine": { "bend_forward": 12 }, "head": { "nod_down": 10 } } },
             { "from": 0.4, "to": 0.9, "fade": 0.2, "set": { "hand_l": "fist" }, "reach": { "hand_l": { "by": [0, 0.1, 0] } } } ] }
```

`set` gives a control a value, `add` changes what it does by so much and keeps its movement: `"head": { "turn_left": 40 }` looks to the left all the way. `reach` with `by` moves a hand or foot by [left, up, front] metres from where it is, here 10 cm up, and `to` brings it to a place. `hand` means both. An arm that is stretched out, as in a punch, has no 10 cm left: leave that moment out with `from` and `to`. Without `from` and `to` the change holds for the whole move.

## The small bones: do not forget them

Bones with `_mid_` or `twist` in their name keep knees, elbows, hips, shoulders and wrists full. **They have to follow the main bones in every frame.** If they stay still, knees and wrists cave in and skin comes through the clothes. `make` and `edit` write them, and the animations that came with the character have them. For animations from anywhere else:

- three.js: `crayon-character.js` does it. In your own code: `rig.take(object, true)` after each `mixer.update()`.
- Godot and Blender: the Crayon Rig add-on puts them on the character.
- Anywhere else: `rig.json` names for each of them the bone it follows and how much. In `crayon-rig.js` it is `follow()`, a short function that can be moved to any language.

Never move them by hand, and leave the bones inside the palm (`_metacarpal_`) still.

Bones that start with `cloth_` carry the clothes. The animations that came with the character bring their own movement of the fabric. `make` and `edit` let the clothes go along with the body, and so does `crayon-character.js`; elsewhere `extras.follows` of each of these bones says which bones it goes with, and how much.

## In code

```js
import { Rig, animate, inspect } from './crayon-rig.js';
const rig = new Rig(Rig.joints(character));      // a three.js object, in the pose of the file
rig.zero().pose({ arm_r: { lift: 90, toward: 0 }, hand_r: 'point' }).stand();
rig.reach('hand_l', { near: 'chest', by: [0.05, 0, 0.3] }, { palm: 'in' });
rig.check();                                     // [] when nothing is wrong
rig.apply(character);
rig.take(character).numbers();                   // reads any pose back
```

`rig.json` holds for each bone: what it is, its side, parent, length, rest, the control that moves it, what a turn about each of its own axes does, and its name in Unity and Mixamo. The bones have the names of the Unreal mannequin.
