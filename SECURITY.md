# Security

Please do not open a public issue for a security problem. Use "Report a vulnerability" in the Security tab of this repository, or write to <tushar@usecrayon.ai>.

Useful to include: what you did, what happened, and the browser or program with its version.

## What to expect from this project

- The editor runs in your browser. It has no account and no server, and it does not send your characters anywhere.
- `npm start` serves the editor to your own computer only.
- The add-ons watch your Downloads folder for files named `crayon_*.zip`. They ask before they bring anything in, and they can be told not to look there. They take only models, pictures and data, and never a script from a downloaded zip.
- Characters, animations and packs that you open are checked before use. Numbers are kept inside the ranges of the sliders, and files that ask for far more memory than they hold are refused. A picture with a very large number of pixels can still slow the page down.
