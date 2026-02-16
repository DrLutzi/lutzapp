# Lightweight Utility for Texture Synthesis - Library and Application

**LutzApp** is a personnal lightweight GUI application designed for pre-computations used for texture synthesis generation and rendering, testing outputs, saving generated images.
It is based on **LibLutz**, also distributed with the app.

## Features

- Interactive GUI for texture synthesis
- Pre-computation tools for rendering texture synthesis
- Interactive export for pre-computations and tests
- Support for experimental texture synthesis algorithms

It notably features the precomputation code for the Godot implementation of **[LG26] Real-time by-example synthesis and filtering using local statistics exchange**, Eurographics 2026.

## Requirements

- C++14
- Qt6
- Eigen3

## What it does
The way images are handled is inspired from [ASTex](https://github.com/ASTex-ICube/ASTex), but n-channel images are handled by storing n scalar images rather than an n-sized vector for each texel, giving it a somewhat better flexibility for handling PBR textures.
It also uses the Eigen library to deal with linear algebra, like computing a PCA.

## Installation
1. Ensure that Qt6 and Eigen3 are installed on your system.
2. Clone the repository.
3. Compile LibLutz with Qt, preferably using QtCreator.
4. Compile Lutzapp with Qt, preferably using QtCreator.

## Disclaimer
While I believe that I code fairly well, this is still a research and prototype engine designed for me and me only, and tested while I write it without any kind of serious test. The best way to use it is to take my code piece by piece and try to make something with it in your own environment.
