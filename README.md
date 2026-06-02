# Image Steganography in C (LSB Encoding)

This is a command-line tool I built in C that hides a text file inside a 24-bit BMP image and later pulls it back out, byte for byte. It works by tucking the secret data into the least significant bit of each colour byte in the image, so the picture looks unchanged to the eye while quietly carrying a hidden payload.

The repository holds two copies of the same program. The `v1-original` folder is the implementation as I first wrote it during the project. The `v2-improved` folder is the same design after I went back through it as a security audit, fixed the crashes and edge cases I found, and tightened up the file handling. Both encode and decode the same way and produce identical output on valid input; the improved version simply refuses to fall over when it is fed bad input.

## What "LSB steganography" means here

Every pixel in a 24-bit BMP is three bytes: one each for blue, green and red. The lowest bit of each byte barely affects the colour, so changing it is invisible in practice. To hide one byte of secret data I take eight image bytes and overwrite the bottom bit of each with one bit of my secret byte, most significant bit first. To read it back I walk the same eight bytes, collect the bottom bit of each, and reassemble the original byte.

That single trick is applied to everything the program stores: a short magic string, the length of the file extension, the extension itself, the size of the secret file, and finally the secret bytes.

## How a BMP file is laid out

Understanding the file format is the whole game, because the encoder has to leave the header untouched and only start meddling with the pixel data that follows it.

A standard 24-bit BMP begins with a 54-byte header made of two parts:

- The first 14 bytes are the file header. Bytes 0–1 are the signature `BM`, bytes 2–5 are the total file size, and bytes 10–13 hold the offset where the pixel array begins (54 for the images I use).
- The next 40 bytes are the information header. The fields I care about most are the width at byte offset 18 and the height at byte offset 22, each a 4-byte little-endian integer. Byte offset 28 holds the bits per pixel, which is 24 for the images this tool targets.

Everything from byte 54 onward is the raw pixel array, three bytes per pixel. That pixel array is the only region I modify. I copy the 54-byte header straight across to the output image so the result is still a perfectly valid BMP that any image viewer will open.

## How the files fit together

The code is split so that the shared vocabulary, the encoder, the decoder, and the driver each live on their own.

- `types.h` defines the small shared types: a `uint` alias, a `Status` enum used as the return type across the whole project, and an `OperationType` enum that records whether the user asked to encode or decode.
- `common.h` defines the magic string `#*` that marks an image as one this tool has written. The decoder reads it first and refuses to continue if it is missing, which is how the program tells a stego image apart from an ordinary one.
- `encode.h` and `encode.c` hold the `EncodeInfo` structure and the full encoding pipeline: validating the arguments, opening the files, checking the image is big enough, copying the header, and writing the magic string, the extension metadata, the file size and the secret data into the pixel LSBs.
- `decode.h` and `decode.c` hold the `DecodeInfo` structure and the reverse pipeline: opening the stego image, verifying the magic string, reading back the extension size, the extension, the file size and finally the hidden bytes into the output file.
- `main.c` is the entry point. It parses the command line, decides whether this is an encode or a decode run, and calls into the matching workflow, reporting success or failure at each stage.
- `Makefile` compiles the three `.c` files into a single executable called `stego`.

The flow of control during encoding runs in this order: `main` → `check_operation_type` → `read_and_validate_encode_args` → `do_encoding`, and inside `do_encoding` the sequence is `open_files` → `check_capacity` → `copy_bmp_header` → `encode_magic_string` → `encode_size` (extension length) → `encode_secret_file_extn` → `encode_secret_file_size` → `encode_secret_file_data` → `copy_remaining_img_data`. Decoding mirrors this exactly in reverse.

## Building

I use `gcc` and `make`. From inside either version folder:

```
make
```

The improved version compiles cleanly with `-Wall -Wextra -std=c11` and produces no warnings. The build leaves an executable named `stego` in the same folder. To remove the build artefacts:

```
make clean
```

If I prefer to compile by hand without the Makefile:

```
gcc -Wall -Wextra main.c encode.c decode.c -o stego
```

## Running

There are two modes, selected by the first flag.

To hide `secret.txt` inside `beautiful.bmp` and write the result to `stego.bmp`:

```
./stego -e beautiful.bmp secret.txt stego.bmp
```

The output file name is optional. If I leave it off, the program writes to `stego.bmp` by default:

```
./stego -e beautiful.bmp secret.txt
```

To recover the hidden text from a stego image into `decode.txt`:

```
./stego -d stego.bmp decode.txt
```

The output name is again optional and defaults to `decode.txt`:

```
./stego -d stego.bmp
```

A quick way to confirm everything works is to encode and then decode, and check the recovered file matches the original:

```
./stego -e beautiful.bmp secret.txt stego.bmp
./stego -d stego.bmp out.txt
diff secret.txt out.txt
```

If `diff` prints nothing, the round trip was lossless.

## Constraints to keep in mind

The source image has to be a 24-bit uncompressed BMP, and it has to be large enough to hold the payload. The capacity check requires the image to have more pixel bytes than `(2 + 4 + 4 + 4 + secret_size) * 8` plus the 54-byte header, so a tiny image will be rejected before any writing happens. The secret is expected to be a `.txt` file. Decoding only succeeds on an image this tool actually wrote, because the magic string check at the start will fail on any ordinary image.

## What changed between the two versions

The improved version closes three input paths that crashed the original with a segmentation fault: running the program with no arguments at all, passing a decode target whose name contains no dot, and asking the decoder to write to an output name with no dot. It also opens every file in binary mode so the tool behaves identically on Windows, checks the return value of every read and write, closes every file on both the success and failure paths instead of relying on process exit, guards the decoded extension length so a corrupt image cannot overflow a fixed buffer, and gives every function a defined return value. The encoding logic and the on-image data format are unchanged, so a file encoded by one version decodes correctly with the other.
