# Run Log

A Geode mod for Geometry Dash 2.2081 (Android 64-bit and Windows) that shows your best runs per start position.

## Get the .geode file from GitHub

1. Create a new repository and upload **everything** in this folder, including the `.github` folder.
2. Open the **Actions** tab. The build starts on each push to `main`.
3. When it is green, open the run and download **Build Output** at the bottom.
4. Unzip it and put the `.geode` file in your Geode `mods` folder.

## Before you publish

- In `mod.json`, change `yourname` in `id` and `developer`.
- Replace `about.md` with your own text, and add a `logo.png` if you like.

## Code

- `src/main.cpp`: what happens in the level and the on-screen text.
- `src/Runs.hpp`: how runs are stored.
