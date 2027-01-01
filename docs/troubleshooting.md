# When something goes wrong

## Starting

| What you see | What to do |
| --- | --- |
| `EADDRINUSE` | Another program uses port 8080. Start with `PORT=9000 npm start` and open http://localhost:9000 |
| `npm: command not found` | Install [Node.js](https://nodejs.org) 20 or newer |
| The page says that 3D graphics are blocked | Close other heavy pages, start the browser again, and check that hardware acceleration is on |
| An empty page after opening `index.html` directly | Use `npm start`. The editor does not run from a file |

## In the editor

| What you see | What to do |
| --- | --- |
| It is slow | Open **Graphics** and choose Medium, then Low |
| The clothes stand still | Moving cloth is off with Low graphics, at low detail and on stiff outfits such as Suit |
| Clothes look simpler than in the download | On slower computers the screen shows simpler clothes. Downloads always have the detailed ones |
| My character is gone | It was kept in the browser's data. Use **Save file** for anything that matters |
| An imported character is grey | Choose the textures together with the file, or a zip with both |
| An arm is twisted after opening an animation file | Open **New move**, **Animation files** again and check which joint was taken for which part |

## After an export

| What you see | What to do |
| --- | --- |
| The zip is in Downloads, but nothing happens in the program | Check that the add-on is turned on, and that the browser saves to the usual Downloads folder. The add-ons look only at files from the last hour, and ask about each file once. If you said no, open the zip with **Open a Character** in the program, or with `node crayon.mjs bring FILE.zip` |
| `There is no character for Three.js` | Press **Three.js** under **Send to a program**, not a Download button. Or name the file: `node crayon.mjs bring FILE.zip` |
| `Not copied: ... Scripts come from the folder of this helper` | Save the helper again and keep all its files together in your project |
| `This zip was not made by Crayon Humans` | The zip is damaged, was packed again, or lists files that a character does not have. Export it again |
| The page says that the character did not load | Open it through a web server, such as `npx serve public`, and check that the name in the page is the name of the folder |
| The character jumps back at every step | It was exported with **Moves forward**. Turn on root motion, or export again with **In place** |
| The feet slide | Move the character at the speed of the animation: `hero.speed('Walk')` in Three.js, `metresPerSecond` in `crayon.json` elsewhere |
| Knees and wrists cave in with an animation from elsewhere | Small helper bones have to follow the main ones, see [Export](export.md#what-is-in-the-model) |

## Questions

**Is anything uploaded?** No. There is no server. Photos, videos and files are read on your computer.

**Can I use a character in my game, also if I sell it?** Yes, with the credit "Made with Crayon Humans by Crayon". The CMU animations must not be sold on their own. See [CREDITS.md](../CREDITS.md).

**Can I have two characters at once?** Not in the editor. Export them one by one and put them together in your program.

**Can I make animals?** No. Layers can add horns, tails and ears to a person.

**Which browsers work?** Chrome, Firefox and WebKit, the engine of Safari, on a Mac. In all three, automatic tests changed a character, made a knight, shaped a face after a photo and downloaded files. The same engine also ran it in a window the size of an iPhone. Windows and real phones have not been tested.

Found something else? Open an issue with your browser, the steps, and what you expected to see.
