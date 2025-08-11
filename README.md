# Image Steganography
A C-based tool for encoding and decoding text inside BMP images using LSB method.

## Features
- 100% data retrieval accuracy
- Works with BMP format
- Command-line interface

## Technologies
Embedded C, File Handling, Bitwise Operations

## How to Run
gcc steganography.c -o steg
./steg encode image.bmp secret.txt
./steg decode image.bmp output.txt
