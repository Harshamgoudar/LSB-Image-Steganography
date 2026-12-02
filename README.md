# LSB Image Steganography in C

## Project Description

LSB (Least Significant Bit) Image Steganography is a C programming project used to hide secret text files inside BMP images without making noticeable changes to the original image.

This project uses the Least Significant Bit (LSB) technique to encode secret data into image pixels. The hidden data can later be extracted from the encoded image using the decoding process.

## Features

- Hide secret text files inside BMP images.
- Extract hidden data from stego images.
- Uses the Least Significant Bit (LSB) technique.
- Supports file extension and file size encoding.
- Validates the magic string before decoding.
- Checks image capacity before encoding.
- Supports custom output filenames.
- Preserves the original BMP image.

## Technologies Used

- Programming Language: C
- File Handling
- Bitwise Operators
- Pointers
- Structures
- Command-Line Arguments
- LSB (Least Significant Bit) Technique

## Project Structure

text
LSB-Image-Steganography/
│
├── main.c
├── encode.c
├── encode.h
├── decode.c
├── decode.h
├── common.h
├── types.h
├── .gitignore
└── README.md


## Compilation

Compile the project using GCC:

bash
gcc *.c -o steganography

## Execution

### 1. Encoding

To hide a secret text file inside a BMP image:

bash
./steganography -e beautiful.bmp secret.txt stego.bmp


Arguments:
- `-e` : Encoding operation.
- `beautiful.bmp` : Original source image.
- `secret.txt` : Secret file to hide.
- `stego.bmp` : Output image containing hidden data.

### 2. Decoding

To extract the hidden file:

bash
./steganography -d stego.bmp decoded

Arguments:
- `-d` : Decoding operation.
- `stego.bmp` : Image containing hidden data.
- `decoded` : Output filename.

## Working Principle

The project uses the Least Significant Bit technique.

1. Read the original BMP image.
2. Check whether the image has sufficient capacity.
3. Copy the BMP header into the output image.
4. Encode the magic string.
5. Encode the secret file extension size.
6. Encode the secret file extension.
7. Encode the secret file size.
8. Encode the secret file data into the LSBs of image bytes.
9. Copy the remaining image data.

During decoding, the program reads the encoded LSBs and reconstructs the original secret file.

## Sample Output

### Encoding

Selected for encoding
Encoding arguments validated successfully
Image has sufficient capacity
Header copied successfully
Magic string encoded successfully
Secret file extension encoded successfully
Secret file size encoded successfully
Secret file data encoded successfully
Encoding completed successfully

### Decoding

Selected for decoding
Files opened successfully
Magic string decoded successfully
Secret file extension decoded successfully
Secret file size decoded successfully
Secret file data decoded successfully
Decoding completed successfully

## Learning Outcomes

- Understanding bitwise operations in C.
- Working with binary files.
- Understanding file pointers and file handling.
- Using structures and functions.
- Implementing data hiding using LSB techniques.
- Working with command-line arguments.

## Author

Harsha M Goudar

Electrical & Electronics Engineering Graduate

GitHub: [Harshamgoudar](https://github.com/Harshamgoudar)

## Repository

[LSB Image Steganography](https://github.com/Harshamgoudar/LSB-Image-Steganography)
