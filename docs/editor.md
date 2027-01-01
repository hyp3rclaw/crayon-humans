# The editor, screen by screen

Names in **bold** are written the same way in the editor. Left and right always mean the character's own left and right.

![The editor](images/start.jpg)

| | |
| --- | --- |
| 1 | The tabs [Character](#character), [Customise](#customise) and [Animate](animations.md) |
| 2, 3 | Male or female, and the people to start from |
| 4 | [Your own character](#bringing-your-own-character), a photo or a saved file |
| 5 | [The stage](#the-stage) |
| 6 | With colours, or only the shape |
| 7 | Camera, bones, mesh, weights and labels |
| 8, 9 | The play bar, and the way to the [animation editor](animations.md#edit-an-animation) |
| 10 | Saves the character as a file, to open again later |
| 11 | The [export screen](export.md) |

## The stage

| Do this | What happens |
| --- | --- |
| Drag | Turn the view |
| Scroll or pinch | Closer or further away |
| Space | Play or pause |
| , and . | One frame back or on |
| Ctrl or Cmd and Z | Undo |
| Ctrl or Cmd, Shift and Z | Redo |
| Escape | Close, or one step back |

The bar at the bottom plays the animation. Drag along it to look at one moment. Press the time to type an exact second or frame. **Centered** keeps the character in the middle. **Edit** opens the [animation editor](animations.md#edit-an-animation).

Buttons at the top of the stage:

| Button | What it does |
| --- | --- |
| **Textured**, **Clay** | With colours, or only the shape |
| The bell | What is new |
| **Help** | A short tour, answers and the keys |
| **Graphics** | Quality, detail, textures, shadows, resolution, moving cloth and hair |
| **View** | Camera on the face or hands, bones, mesh, skin weights, labels |

## Character

![The eight people](images/crew.jpg)

- Pick **Male** or **Female**, then one of the eight people. Each has three moves of their own to try.
- **Your own character** opens a rigged FBX, GLB, glTF or VRM, or a zip of one with its textures.
- **From a photo** shapes the face after a photo. Use a clear face from the front in even light.
- **A saved character file** opens what **Save file** made.

### Bringing your own character

| Topic | What to expect |
| --- | --- |
| Works | Characters with a hip, two legs and two arms, in any size and pose, such as Mixamo, Unreal, Unity, 3ds Max Biped, Rigify, VRM and Character Creator |
| Does not work | Blender, Maya and 3ds Max project files, Draco or KTX2 compression, animals |
| Moves | Hips, back, neck, head, arms, legs, hands, fingers and toes. Hair, capes and tails do not swing |
| Stays with the built-in people | Sliders, clothes, faces, sculpting and the animation editor |

If a joint is not recognised, the editor asks you which one it is and remembers the answer for that skeleton.

## Customise

| Section | What is there |
| --- | --- |
| **Body** | A ready build, then height, weight, muscle and age. **Advanced** has single parts |
| **Face** | Every part of the face, expressions, and the 52 face shapes other programs know |
| **Skin** | Skin tone, eye colour, skin details, brows, lashes, lips and the hairline |
| **Hair** | Facial hair, hairstyle, colour, length, volume and curls. **Brush** lets you comb and cut by hand |
| **Clothes** | Ready looks, or top, bottom and shoes one by one |
| **Layers** | Armour, capes, horns, tails and your own 3D models over the clothes |

![Body](images/body.jpg)

The panel for **Body**. Drag a slider, or press its number to type one. Double-click puts it back to 0.

Under **Clothes**, each top and bottom also has:

- **Colour**
- **Fit and length**: tighter, looser, shorter or longer
- **Fabric and print**
- **Your picture or logo**: on the front or back, once or as a pattern
- **How the cloth moves and shines**

Above the panel are reset, undo, redo, **Randomise** and **Sculpt**.

### Layers

![Layers](images/layers.jpg)

1. **Layers** in the list on the left.
2. **Add layer** puts on something new, also a 3D model of your own.
3. The groups. Press one to fold it.
4. Press a name to change that piece: material, colours, shape, and how it moves.
5. The eye hides a piece and shows it again.
6. **Sculpt**, see below.
7. Undo and redo.

### Sculpt

![Sculpt](images/sculpt.jpg)

1. The three pages, see the table.
2. Face or body.
3. The part you work on. You can also click it on the person.
4. Both sides, or only the character's own left or right.

| Page | What it does |
| --- | --- |
| **Shape** | Sliders for every part, for both sides or only one. **Points to pull** moves lips, eyes and nose directly |
| **Brush** | Grab, Build, Smooth, Flatten, Pinch, Crease and Restore. Shift smooths with any brush, [ and ] change the size |
| **Picture** | Puts a picture of a face beside the character and shows how far the two are apart |

**Clear all sculpting** takes away everything done here and keeps the sliders of Customise.

## Animate

See [Animations](animations.md).

## The test yard

Open http://localhost:8080/play.html to walk around with one of the eight people: W A S D to move, Shift for faster, Space to jump, C to crouch. The page lists all keys.

## Where your work is kept

The editor remembers the last character in your browser. It is gone when you clear the browser's data, so press **Save file** for anything that matters. Photos, videos and files that you open are read on your computer and not uploaded.
