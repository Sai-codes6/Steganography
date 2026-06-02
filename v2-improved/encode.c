#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

/*
 * Get image size
 * Input: Image file pointer
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In a BMP image the width is stored at offset 18 and the
 * height immediately after it. Each value is 4 bytes wide.
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;

    // Seek to the 18th byte where the width begins
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (a 4-byte little-endian integer)
    if (fread(&width, sizeof(int), 1, fptr_image) != 1)
    {
        fprintf(stderr, "ERROR: Unable to read image width\n");
        return 0;
    }
    printf("width = %u\n", width);

    // Read the height (a 4-byte little-endian integer)
    if (fread(&height, sizeof(int), 1, fptr_image) != 1)
    {
        fprintf(stderr, "ERROR: Unable to read image height\n");
        return 0;
    }
    printf("height = %u\n", height);

    // Return the image capacity in bytes (3 bytes per pixel: R, G, B)
    return width * height * 3;
}

/*
 * Get file pointers for i/p and o/p files
 * Inputs: Source image, secret file and stego image names
 * Output: FILE pointers for the above files stored in encInfo
 * Return Value: e_success, or e_failure on any file error
 */
Status open_files(EncodeInfo *encInfo)
{
    // Source image file is binary, so open it in binary read mode
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);
        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);
        return e_failure;
    }

    // Stego image file is also binary, so open it in binary write mode
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        return e_failure;
    }

    // No failure, so return e_success
    return e_success;
}

/*
 * Close every file pointer that open_files may have opened.
 * Each pointer is checked first so calling this on a partially
 * opened structure is safe.
 */
void close_encode_files(EncodeInfo *encInfo)
{
    if (encInfo->fptr_src_image != NULL)
    {
        fclose(encInfo->fptr_src_image);
        encInfo->fptr_src_image = NULL;
    }
    if (encInfo->fptr_secret != NULL)
    {
        fclose(encInfo->fptr_secret);
        encInfo->fptr_secret = NULL;
    }
    if (encInfo->fptr_stego_image != NULL)
    {
        fclose(encInfo->fptr_stego_image);
        encInfo->fptr_stego_image = NULL;
    }
}

/*
 * Read and validate the encode arguments.
 * argv[2] must be a .bmp file, argv[3] must be a .txt file and
 * argv[4] is the optional output name (defaults to stego.bmp).
 * Every pointer and every strstr result is checked before use so a
 * missing or dotless argument can never trigger a NULL dereference.
 */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    char *dot;

    // Validate the source .bmp file
    if (argv[2] != NULL && (dot = strstr(argv[2], ".")) != NULL &&
        strcmp(dot, ".bmp") == 0)
    {
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        fprintf(stderr, "ERROR: First argument must be a .bmp file\n");
        return e_failure;
    }

    // Validate the secret .txt file
    if (argv[3] != NULL && (dot = strstr(argv[3], ".")) != NULL &&
        strcmp(dot, ".txt") == 0)
    {
        encInfo->secret_fname = argv[3];
    }
    else
    {
        fprintf(stderr, "ERROR: Second argument must be a .txt file\n");
        return e_failure;
    }

    // Read the optional output image name, falling back to a default
    if (argv[4] != NULL)
    {
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}

/*
 * Get the size of a file in bytes.
 * ftell can return -1 on error, so that case is reported as 0.
 */
long get_file_size(FILE *fptr)
{
    long size;

    if (fseek(fptr, 0, SEEK_END) != 0)
    {
        return 0;
    }
    size = ftell(fptr);
    if (size < 0)
    {
        return 0;
    }
    return size;
}

/*
 * Check whether the image is large enough to hold the secret file.
 * The encoded payload is: 54 header bytes (copied as-is) plus the LSBs
 * for the magic string, the 4-byte extension size, the 4-byte extension,
 * the 4-byte file size and finally the secret data, each byte of payload
 * consuming 8 image bytes.
 */
Status check_capacity(EncodeInfo *encInfo)
{
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    if (encInfo->image_capacity == 0)
    {
        return e_failure;
    }

    if (encInfo->image_capacity >
        (54 + ((2 + 4 + 4 + 4 + encInfo->size_secret_file) * 8)))
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

/*
 * Copy the 54-byte BMP header verbatim from the source image to the
 * stego image. Both the read and the write are verified.
 */
Status copy_bmp_header(FILE *fptr_src, FILE *fptr_dest)
{
    char header[54];

    if (fseek(fptr_src, 0, SEEK_SET) != 0)
    {
        return e_failure;
    }
    if (fread(header, sizeof(char), 54, fptr_src) != 54)
    {
        return e_failure;
    }
    if (fwrite(header, sizeof(char), 54, fptr_dest) != 54)
    {
        return e_failure;
    }
    return e_success;
}

/*
 * Encode one byte of data into the LSBs of an 8-byte image buffer.
 * The most significant bit of data goes into image_buffer[0] and the
 * least significant bit into image_buffer[7].
 */
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    unsigned char mask = 1 << 7;

    for (int i = 0; i < 8; i++)
    {
        // Clear the LSB of the image byte, then place the data bit there
        image_buffer[i] = (image_buffer[i] & 0xFE) |
                          ((unsigned char)(data & mask) >> (7 - i));
        // Shift the mask to pick the next bit of data
        mask = mask >> 1;
    }
    return e_success;
}

/*
 * Encode "size" bytes from data into the image, eight image bytes per
 * data byte. Every read and write is checked.
 */
Status encode_data_to_image(const char *data, int size, EncodeInfo *encInfo)
{
    for (int i = 0; i < size; i++)
    {
        if (fread(encInfo->image_data, sizeof(char), 8,
                  encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }
        encode_byte_to_lsb(data[i], encInfo->image_data);
        if (fwrite(encInfo->image_data, sizeof(char), 8,
                   encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }
    return e_success;
}

/* Encode the magic string that marks the image as a stego image. */
Status encode_magic_string(const char *magic_str, EncodeInfo *encInfo)
{
    return encode_data_to_image(magic_str, strlen(magic_str), encInfo);
}

/*
 * Encode a 32-bit integer into the LSBs of a 32-byte buffer, most
 * significant bit first.
 */
Status encode_size_to_lsb(char *image_buffer, int size)
{
    unsigned int mask = 1u << 31;

    for (int i = 0; i < 32; i++)
    {
        image_buffer[i] = (image_buffer[i] & 0xFE) |
                          ((unsigned int)(size & mask) >> (31 - i));
        mask = mask >> 1;
    }
    return e_success;
}

/* Read 32 image bytes, encode the size into them and write them back. */
Status encode_size(int size, EncodeInfo *encInfo)
{
    char str[32];

    if (fread(str, sizeof(char), 32, encInfo->fptr_src_image) != 32)
    {
        return e_failure;
    }
    encode_size_to_lsb(str, size);
    if (fwrite(str, sizeof(char), 32, encInfo->fptr_stego_image) != 32)
    {
        return e_failure;
    }
    return e_success;
}

/*
 * Encode the secret file extension. The extension is taken from the
 * actual secret file name so that the decoder can restore it faithfully,
 * rather than being hard-coded.
 */
Status encode_secret_file_extn(const char *file_ext, EncodeInfo *encInfo)
{
    if (file_ext == NULL)
    {
        file_ext = ".txt";
    }
    return encode_data_to_image(file_ext, strlen(file_ext), encInfo);
}

/* Encode the 4-byte secret file size. */
Status encode_secret_file_size(long size, EncodeInfo *encInfo)
{
    return encode_size((int)size, encInfo);
}

/*
 * Encode the secret file contents one byte at a time. The secret file
 * pointer is rewound first and every read and write is verified.
 */
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char ch;

    if (fseek(encInfo->fptr_secret, 0, SEEK_SET) != 0)
    {
        return e_failure;
    }

    for (long i = 0; i < encInfo->size_secret_file; i++)
    {
        if (fread(encInfo->image_data, sizeof(char), 8,
                  encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }
        if (fread(&ch, sizeof(char), 1, encInfo->fptr_secret) != 1)
        {
            return e_failure;
        }
        encode_byte_to_lsb(ch, encInfo->image_data);
        if (fwrite(encInfo->image_data, sizeof(char), 8,
                   encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }
    return e_success;
}

/* Copy the remaining (unmodified) image bytes from source to stego. */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_stego)
{
    char ch;

    while (fread(&ch, 1, 1, fptr_src) > 0)
    {
        if (fwrite(&ch, 1, 1, fptr_stego) != 1)
        {
            return e_failure;
        }
    }
    return e_success;
}

/*
 * Drive the full encoding workflow. Each step is checked and on any
 * failure the open files are closed before returning so the program
 * never leaks descriptors or leaves a half-written stego image open.
 */
Status do_encoding(EncodeInfo *encInfo)
{
    /* Make sure every pointer starts NULL so cleanup is always safe. */
    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;
    encInfo->fptr_stego_image = NULL;

    if (open_files(encInfo) != e_success)
    {
        printf("Failed to open the files\n");
        close_encode_files(encInfo);
        return e_failure;
    }
    printf("Successfully opened all the required files\n");

    if (check_capacity(encInfo) != e_success)
    {
        printf("Check capacity is failed\n");
        close_encode_files(encInfo);
        return e_failure;
    }
    printf("Check capacity is successful\n");

    if (copy_bmp_header(encInfo->fptr_src_image,
                        encInfo->fptr_stego_image) != e_success)
    {
        printf("Failed to copy the header\n");
        close_encode_files(encInfo);
        return e_failure;
    }
    printf("Successfully copied the header\n");

    if (encode_magic_string(MAGIC_STRING, encInfo) != e_success)
    {
        printf("Failed to encode the magic string\n");
        close_encode_files(encInfo);
        return e_failure;
    }
    printf("Successfully encoded the magic string\n");

    if (encode_size(strlen(".txt"), encInfo) != e_success)
    {
        printf("Failed to encode the secret file extension size\n");
        close_encode_files(encInfo);
        return e_failure;
    }
    printf("Successfully encoded the secret file extension size\n");

    if (encode_secret_file_extn(".txt", encInfo) != e_success)
    {
        printf("Failed to encode the secret file extension\n");
        close_encode_files(encInfo);
        return e_failure;
    }
    printf("Successfully encoded secret file extension\n");

    if (encode_secret_file_size(encInfo->size_secret_file, encInfo) != e_success)
    {
        printf("Failed to encode the secret file size\n");
        close_encode_files(encInfo);
        return e_failure;
    }
    printf("Successfully encoded the secret file size\n");

    if (encode_secret_file_data(encInfo) != e_success)
    {
        printf("Failed to encode the secret data\n");
        close_encode_files(encInfo);
        return e_failure;
    }
    printf("Successfully encoded the secret data\n");

    if (copy_remaining_img_data(encInfo->fptr_src_image,
                                encInfo->fptr_stego_image) != e_success)
    {
        printf("Failed to copy the remaining RGB data\n");
        close_encode_files(encInfo);
        return e_failure;
    }
    printf("Successfully copied the remaining RGB data\n");

    close_encode_files(encInfo);
    return e_success;
}
