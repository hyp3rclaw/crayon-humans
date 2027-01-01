# Tutorial: from nothing to a character in your own game

You will start the editor, dress a man in a rollneck and a long red cape, give him three animations, and walk around with him on a web page of your own. It takes about 15 minutes. You do not need to know 3D.

Want another program instead of a web page? Do steps 1 to 6, then go to [Blender, Godot, Unity or Unreal](#other-programs).

## 1. Start the editor

You need [Node.js](https://nodejs.org) 20 or newer, and a computer with Chrome, Safari or Firefox.

```
git clone https://github.com/hyp3rclaw/crayon-humans.git
cd crayon-humans
npm start
```

Without Git, press **Code**, **Download ZIP**, unpack it, go into the folder `crayon-humans-main` with `cd`, and run `npm start` there.

Open http://localhost:8080. The first person, Kai, is on the stage.

![The editor with Kai](images/start.jpg)

| | |
| --- | --- |
| 1 | The three tabs. **Character** picks a person, **Customise** changes them, **Animate** makes them move |
| 2, 3 | Male or female, and the people to start from. **Cole** is the second one |
| 4 | Open your own character, a photo or a saved file |
| 5 | The stage. Drag to turn, scroll to come closer |
| 6, 7 | With or without colours, and what to show: bones, weights, mesh, labels |
| 8, 9 | Play, pause or drag through the animation, and change it |
| 10, 11 | Save the character to go on later, or export it for a game |

A card may offer to show you around. You can take the tour or press **No thanks**.

## 2. Dress him

Press **Cole**, the second person (3). He comes onto the stage and walks.

Open **Customise**, then **Clothes**. Under **Top** press **Roll neck**. Under **Bottom** press **Chinos**.

![Cole in a rollneck and chinos](images/clothes.jpg)

1. **Clothes** in the list on the left.
2. **Looks** are whole outfits. **Top**, **Bottom** and **Shoes** change one piece.
3. Press a picture to put it on.
4. Colours for this piece. Further down are its fit and length.

Now the cape. Open **Layers**, press **Add layer** and pick **Cape**. It is red with a gold border, and the view turns to his back. Drag the stage to turn him round again.

## 3. Change a piece

Press the arrow beside the name **Cape**. You are back in the list of all pieces that go over the clothes. Cole has one: the cape.

![Cole and his cape in the list of layers](images/layers.jpg)

1. **Layers** in the list on the left.
2. **Add layer** puts on something new, also a 3D model of your own.
3. Pieces are in groups. Press one to fold it.
4. Press a name to change that piece.
5. The eye hides a piece and shows it again.
6. **Sculpt** shapes face and body by hand.
7. Undo. The arrow beside it is redo, the first button is reset, and the dice makes a random person.

Press **Cape**. Drag **Length** to the left and watch the cape get shorter.

![Settings of the cape](images/cape.jpg)

1. Back to the list.
2. Material, such as wool or leather, and the lower edge, straight or torn.
3. Colours of the cloth, its border and its lining. The clasp has the colour of the border.
4. Width, length and folds.
5. More settings: how it swings, a picture of your own, stitching.
6. **Remove** takes the piece off. **Duplicate** makes a second one, **Reset** puts it back to how it was.

## 4. Change the body and the face

Open **Body** and drag **Height** to the right. His clothes grow with him. The numbers at the top left of the stage say how tall and heavy he is.

![Body sliders](images/body.jpg)

**Face**, **Skin** and **Hair** work the same way. **Sculpt**, above the panel, has finer controls.

Made a mistake? The arrows above the panel are undo and redo. Double-click a slider to put it back to 0.

## 5. Pick three animations

Open **Animate**, then **Games**. The list shows what a third person game needs.

1. Press **+** beside **Idle**, **Walk** and **Run**. Each + turns into a tick. The moves are now in a pack of your own.
2. Press **Walk** to see it on the stage.

![Animations for a third person game](images/animate.jpg)

| | |
| --- | --- |
| 1 | **Games**, sorted by what a game needs |
| 2 | Search all moves in plain words |
| 3 | The kind of game |
| 4 | Press a name to play the move |
| 5 | Put it into your pack |
| 6 | Change this move |
| 7 | Takes: the same move, done in different ways. Pick the one you like |
| 8 | Bring your own animation or make a new one |
| 9 | Export all moves of this list at once |

Now open **Packs** and press **My pack**.

![Your pack with three moves](images/pack.jpg)

1. **Packs** in the list on the left.
2. **Save as a file** keeps the pack for another character.
3. **Export for a game** is the next step.

## 6. Export

This is a good moment to press **Save file** at the top. It keeps the character, so you can go on another day.

Still in your pack, press **Export for a game**. The picture shows the export screen: closed on the left, then with its folds open.

![The export screen](images/export.jpg)

- **1:** Type a name: `Rowan`. The web page in step 8 looks for this name.
- **4:** Press **LOD 1**. That is the detail for normal play. LOD 0 is for close-ups and makes a bigger file.
- **7:** Open **Animations**. **My pack (3)** is already chosen.
- **8:** Leave **In place** on: your game will move the character.

[Export](export.md) explains all the other numbers.

## 7. Put him into a web project

Make an empty folder for your game, with a folder `public` inside:

```
mkdir -p my-game/public
```

In the export screen, on the right of the picture above:

1. Open **Send to a program** (11). Press **Set up** beside **Three.js** (12), then **Save the helper** (13). Unpack that zip into `my-game`. You do this only once.
2. Press **Three.js** (15). The browser saves `crayon_Rowan_web.zip` to your Downloads folder.

Then, in `my-game`:

```
node crayon.mjs bring
```

It finds the newest character in Downloads and answers:

```
Rowan is ready in public/characters/Rowan. Animations: Idle, Walk, Run
```

`node crayon.mjs watch` waits for your exports and asks each time. Answer `y` and the character goes into the project.

## 8. Walk around

Copy [`examples/threejs/index.html`](../examples/threejs/index.html) from this repository into `my-game/public`. Then start any small web server, for example:

```
npx serve public
```

Open the address it shows. Walk with W A S D or the arrow keys, and hold Shift to run.

![Rowan on your own page](images/game.jpg)

The page loads three.js from the internet. The whole character part is short:

```js
const hero = await loadCharacter('characters/Rowan/');
scene.add(hero.object);
hero.play('Walk');
hero.speed('Walk');       // metres a second, so the feet do not slide
hero.update(dt, camera);  // in every frame
```

Used another name than Rowan? Change `NAME` in the page.

That is the whole way. Next you could [edit an animation](animations.md#edit-an-animation), [bring your own](animations.md#your-own-animations) or [write your own changes in code](scripting.md).

## Other programs

In every case: open **Send to a program** in the export screen, press **Set up** beside the program, press **Save the add-on**, and follow the steps there once. After that, one press on the name of the program sends the character.

### Blender 4.2 or newer

1. Drag the add-on zip into the Blender window and press OK.
2. Press **Blender** in the export screen. The character appears in the open scene.

Animations of your own: press N in the 3D view, open the tab **Crayon** and choose **Add an Animation**.

### Godot 4.3 or newer

1. Unpack the add-on and put its `addons` folder into your project.
2. Turn on **Crayon Rig** in Project Settings, Plugins.
3. Press **Godot** in the export screen. The character opens as a scene from `res://characters`.

### Unity 2021.3 or newer

1. Unpack the add-on, open your project and double-click `CrayonRig.unitypackage`. Press Import.
2. Press **Unity** in the export screen. The character arrives in `Assets/Characters` as a prefab.

### Unreal 5.3 or newer

1. Unpack the add-on and put the `CrayonRig` folder into the `Plugins` folder of your project. Make that folder if it is not there.
2. Open the project again.
3. Press **Unreal** in the export screen. The character arrives in `Content/Characters`.

The Unity and Unreal add-ons have not been run in those programs yet. If something goes wrong, unpack the zip and import the FBX by hand. [Export](export.md#what-has-been-tested) says what was tested where.

## Before you publish your game

Put this line where people will see it, such as the credits:

> Made with Crayon Humans by Crayon

Each download has a `README.txt` with the credits for the animations you used. Keep those too.
