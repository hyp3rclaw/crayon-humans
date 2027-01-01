# The human rig

Every character has the same skeleton: the same bones, with the same names, in every body, outfit and detail level. An animation that fits one person fits all of them.

![The main bones](images/rig-body.jpg)

The dots are joints. A bone is named after the joint where it starts, so `lowerarm_l` turns at the elbow. `_l` is the character's own left, `_r` its own right.

- [The main bones](#the-main-bones)
- [Hands](#hands)
- [Helper bones](#helper-bones)
- [Size and directions](#size-and-directions)
- [Joint angles](#joint-angles)
- [Skin weights and mesh](#skin-weights-and-mesh)
- [The face](#the-face)
- [Names in other programs](#names-in-other-programs)
- [Look at the rig yourself](#look-at-the-rig-yourself)

## The main bones

```
root                          on the floor, between the feet
└─ pelvis                     the hips. Everything else hangs from here
   ├─ spine_01 … spine_05     five bones, from the lower back to the chest
   │  ├─ neck_01, neck_02
   │  │  └─ head
   │  │     ├─ jaw            with tongue_01 to tongue_04
   │  │     ├─ eye_l, eye_r
   │  │     └─ lids, lips, brows, cheeks, nostrils
   │  └─ clavicle_l
   │     └─ upperarm_l
   │        └─ lowerarm_l
   │           └─ hand_l      with five fingers
   └─ thigh_l
      └─ calf_l
         └─ foot_l
            └─ ball_l         with five toes
```

The right side is the same with `_r`.

| Bone | Joint | What it does |
| --- | --- | --- |
| `root` | None | Stays at 0 0 0. With **Moves forward** it carries the way over the floor |
| `pelvis` | Hips | Moves and turns the whole body. The only main bone that also moves, the others only turn |
| `spine_01` to `spine_05` | Back | Share every bend. Turning only one of them makes a kink |
| `neck_01`, `neck_02`, `head` | Neck | Share a nod or a look to the side |
| `clavicle_l` | Collarbone | Lifts the shoulder. It has to go along when the arm goes above the shoulder |
| `upperarm_l` | Shoulder | Swings the arm |
| `lowerarm_l` | Elbow | Bends one way only |
| `hand_l` | Wrist | Bends and turns the hand |
| `thigh_l` | Hip | Swings the leg |
| `calf_l` | Knee | Bends one way only |
| `foot_l` | Ankle | Tips the foot |
| `ball_l` | Toes | Bends the front of the foot |

### How many bones

| Kind | Bones | Names |
| --- | --- | --- |
| Body | 26 | The bones of the table above, on both sides |
| Fingers | 38 | `thumb_01_l` to `pinky_03_l`, and four `_metacarpal_` bones in each palm |
| Toes | 20 | `bigtoe_01_l` to `littletoe_02_l` |
| Face | 27 | `jaw`, `eye_l`, `eyelid_…`, `lip_…`, `brow_…`, `cheek_l`, `nostril_l`, `tongue_01` to `tongue_04` |
| Helpers | 28 | Names with `twist` or `_mid_` |
| Soft parts | 9 | `soft_belly`, `soft_chest_l`, `soft_thigh_l` and others. They shake a little |
| Hair | 38 | `hair_l_01` and others, strands that swing |
| IK | 7 | `ik_foot_l`, `ik_hand_l` and others, for Unreal. They move no skin |
| Clothes | 0 to about 60 | `cloth_…`, only in an export with moving clothes |

That is 193 bones without moving clothes.

## Hands

![The bones of the left hand](images/rig-hand.jpg)

The back of the left hand. Each finger has three bones that bend: `_01` at the knuckle, `_02` in the middle, `_03` near the tip. The thumb starts at the wrist.

Between `hand_l` and each finger lies a bone in the palm, such as `index_metacarpal_l`. Leave these still.

## Helper bones

![Helper bones of an arm and a leg](images/rig-helpers.jpg)

Orange bones are the main bones, blue dots are helpers. When you bend a real knee, it keeps its thickness. With main bones only, the skin would fold in like a bent hose. Helpers prevent that.

| Helper | Follows | How |
| --- | --- | --- |
| `shoulder_mid_l`, `hip_mid_l` | `upperarm_l`, `thigh_l` | Half of the swing, without the roll |
| `elbow_mid_l`, `knee_mid_l` | `lowerarm_l`, `calf_l` | Half of the bend |
| `wrist_mid_l`, `wrist_mid_front_l`, `wrist_mid_back_l` | `hand_l` | Half way, and they push the skin out on the inside and outside |
| `upperarm_twist_01_l`, `_02_l` | `upperarm_l` | A part of the roll |
| `lowerarm_twist_01_l`, `_02_l` | `hand_l` | A part of the roll, so the forearm turns like a real one |
| `thigh_twist_01_l`, `_02_l`, `calf_twist_01_l` | `thigh_l`, `foot_l` | A part of the roll |

**Never animate helpers by hand.** They have to follow the main bones in every frame:

- Animations that you export from here already move them.
- For animations from somewhere else, `crayon-character.js` and the Blender and Godot add-ons do it.
- In your own code, call `rig.take(object, true)` from `crayon-rig.js` after each `mixer.update()`.

If a knee or wrist looks thin or caved in, the helpers are standing still.

## Size and directions

![Axes](images/rig-axes.jpg)

| | In a GLB |
| --- | --- |
| Unit | 1 is one metre |
| Up | +Y |
| The character looks to | +Z |
| Its own left | +X |

In an FBX, 1 is one centimetre, and in the FBX for Unreal +Z is up. The character has the same size in the program.

- The feet stand at height 0, and `root` lies between them.
- Every bone points along its own +Y, towards the next joint.
- The pose in the file is an **A pose**: arms half way down, elbows slightly bent. VRM uses a T pose, as its format asks for.

## Joint angles

You can turn bones directly. It is easier with the controls of `crayon-rig.js`, which have plain names and count from **standing straight with hanging arms**.

![What the controls do](images/rig-controls.jpg)

| Control | Numbers in degrees | Range |
| --- | --- | --- |
| `spine` | `bend_forward` | -35 to 65 |
| | `lean_left` | -35 to 35 |
| | `turn_left` | -45 to 45 |
| `head` | `nod_down` | -55 to 55 |
| | `tilt_left` | -40 to 40 |
| | `turn_left` | -75 to 75 |
| `shoulder_l` | `up`, `forward` | -15 to 45, -25 to 30. Follows the arm by itself |
| `arm_l` | `lift`: 0 hangs, 90 is level, 180 is up | 0 to 180 |
| | `toward`: 0 front, 90 out to the side, 180 back | -60 to 200 |
| | `turn_in` | -95 to 95 |
| `elbow_l` | 0 is straight | 0 to 146 |
| `wrist_l` | `bend_to_palm` | -75 to 80 |
| | `side_to_thumb` | -40 to 30 |
| | `roll_palm_up` | -90 to 95 |
| `thigh_l` | `lift`: 0 stands, 90 as on a chair | 0 to 135 |
| | `toward`: 0 front, 90 out to the side | -40 to 200 |
| | `turn_out` | -50 to 65 |
| `knee_l` | 0 is straight | 0 to 150 |
| `foot_l` | `toes_up`, `turn_out`, `roll_out` | -50 to 40, -30 to 35, -25 to 25 |
| `toes_l` | `up` | -20 to 70 |

`lift` and `toward` work together. `toward` says in which direction, `lift` says how far. Without `lift`, `toward` does nothing.

`hips` moves and turns the whole body, for example `up: -0.45` to sit on a chair. `hand_l` takes a ready shape such as `fist`, `point` or `relaxed`, or a number for each finger from 0, straight, to 1, closed.

A pose in code:

```js
import { Rig } from './rig/crayon-rig.js';

const rig = new Rig(Rig.joints(character));
rig.zero().pose({
  arm_r: { lift: 90, toward: 90, forearm: 'up' },
  elbow_r: 90,
  hand_r: 'open',
});
rig.apply(character);
```

That is the fifth picture in the first row. Animations, reaching for a place, holding things and all hand shapes are in [RIG.md](../addons/rig/RIG.md).

## Skin weights and mesh

![Skin, weights and mesh](images/rig-weights.jpg)

- **Left:** what you see.
- **Middle:** skin weights. Every colour is one bone. Where two colours blend, both bones pull on the skin. Each point of the skin follows up to four bones.
- **Right:** the triangles, here at LOD 2. There are more of them where the body bends and in the face.

The editor shows the same on your own character: open **View** and choose **Weights** or **Mesh**, or turn **Skeleton** on.

## The face

![Fifteen of the 52 face shapes](images/rig-face.jpg)

The face moves with **face shapes**, also called blendshapes or morph targets. A shape is a number from 0, nothing, to 1, all the way. The picture shows 15 of the 52, each at 1.

They have the ARKit names, so face tracking apps and lip sync tools that use those names can drive them. `Left` and `Right` are the character's own, so `eyeBlinkLeft` closes the eye on the right of the picture.

| Part | Shapes |
| --- | --- |
| Eyes, 14 | `eyeBlink`, `eyeWide`, `eyeSquint`, `eyeLookUp`, `eyeLookDown`, `eyeLookIn`, `eyeLookOut`, each with `Left` and `Right` |
| Brows, 5 | `browDownLeft`, `browDownRight`, `browOuterUpLeft`, `browOuterUpRight`, `browInnerUp` |
| Jaw, 4 | `jawOpen`, `jawForward`, `jawLeft`, `jawRight` |
| Mouth, 23 | `mouthSmile`, `mouthFrown`, `mouthStretch`, `mouthDimple`, `mouthPress`, `mouthLowerDown`, `mouthUpperUp`, each with `Left` and `Right`, and `mouthClose`, `mouthFunnel`, `mouthPucker`, `mouthLeft`, `mouthRight`, `mouthRollLower`, `mouthRollUpper`, `mouthShrugLower`, `mouthShrugUpper` |
| Cheeks and nose, 5 | `cheekPuff`, `cheekSquintLeft`, `cheekSquintRight`, `noseSneerLeft`, `noseSneerRight` |
| Tongue, 1 | `tongueOut` |

There are two more of our own: `pupilDilate` and `pupilConstrict`.

- Shapes add up. A smile is `mouthSmileLeft` and `mouthSmileRight` together, and it looks more real with a little `cheekSquint`.
- LOD 0 and LOD 1 have them. LOD 2 and LOD 3 do not, because nobody sees a face move from that far.
- Teeth, tongue, lashes and brows have the shapes that concern them. Set a shape on every mesh that has it, or the teeth stay behind. `hero.face('jawOpen', 0.5)` does that.
- To leave them out, open **Options** on the export screen and turn off **52 face shapes**. The file gets smaller.

## Names in other programs

The names are those of the Unreal mannequin.

| Here and in Unreal | Unity Humanoid | Mixamo, after `mixamorig:` |
| --- | --- | --- |
| `pelvis` | Hips | Hips |
| `spine_01` | Spine | Spine |
| `spine_03` | Chest | Spine1 |
| `spine_05` | UpperChest | Spine2 |
| `neck_01` | Neck | Neck |
| `head` | Head | Head |
| `clavicle_l` | LeftShoulder | LeftShoulder |
| `upperarm_l` | LeftUpperArm | LeftArm |
| `lowerarm_l` | LeftLowerArm | LeftForeArm |
| `hand_l` | LeftHand | LeftHand |
| `index_01_l` | LeftIndexProximal | LeftHandIndex1 |
| `thigh_l` | LeftUpperLeg | LeftUpLeg |
| `calf_l` | LeftLowerLeg | LeftLeg |
| `foot_l` | LeftFoot | LeftFoot |
| `ball_l` | LeftToes | LeftToeBase |

`spine_02`, `spine_04` and `neck_02` have no partner there. The add-ons set up this table for you.

## Look at the rig yourself

- **In the editor:** under **View**, **Skeleton** shows the bones and **Labels** the name of every part.
- **In a download:** `rig/rig.json` lists each bone with its parent, length, rest pose, control and names. Each program zip has it.
- **In the terminal**, in the folder of a GLB download:

```
node rig/crayon-rig.mjs describe Rowan.glb --bones
```
