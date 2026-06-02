#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "types.h"
#include "common.h"

/*
 * Read and validate the decode arguments.
 * argv[2] must be a .bmp file (the stego image) and argv[3] is the
 * optional output file name, defaulting to decode.txt. Every pointer
 * and every strstr result is checked so a missing or dotless argument
 * can never trigger a NULL dereference.
 */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    char *dot;

    if (argv[2] != NULL && (dot = strstr(argv[2], ".")) != NULL &&
        strcmp(dot, ".bmp") == 0)
    {
        decInfo->stego_image_fname = argv[2];
    }
    else
    {
        fprintf(stderr, "ERROR: Stego image must be a .bmp file\n");
        return d_failure;
    }

    if (argv[3] == NULL)
    {
        decInfo->decoded_file_fname = "decode.txt"; // default output name
    }
    else
    {
        decInfo->decoded_file_fname = argv[3];
    }

    return d_success;
}

/*
 * Get file pointers for the input and output files.
 * Input: stego image (binary read mode)
 * Output: decoded text file (binary write mode)
 * Return Value: d_success, or d_failure on any file error
 */
Status open_files_decode(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return d_failure;
    }

    decInfo->fptr_decoded_file = fopen(decInfo->decoded_file_fname, "wb");
    if (decInfo->fptr_decoded_file == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->decoded_file_fname);
        return d_failure;
    }

    return d_success;
}

/*
 * Close every file pointer that the decode workflow may have opened.
 * Each pointer is checked first so calling this on a partially opened
 * structure is safe.
 */
void close_decode_files(DecodeInfo *decInfo)
{
    if (decInfo->fptr_stego_image != NULL)
    {
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
    }
    if (decInfo->fptr_decoded_file != NULL)
    {
        fclose(decInfo->fptr_decoded_file);
        decInfo->fptr_decoded_file = NULL;
    }
}

/*
 * Decode a single byte from the LSBs of an 8-byte image buffer.
 * image_buffer[0] holds the most significant bit and image_buffer[7]
 * the least significant bit.
 */
Status decode_byte_from_lsb(char *image_buffer, DecodeInfo *decInfo)
{
    char data = 0x00;

    for (int i = 0; i < 8; i++)
    {
        data = data << 1;
        data = data | (image_buffer[i] & 0x01); // parentheses fix the precedence
    }

    decInfo->one_byte = data;
    return d_success;
}

/*
 * Decode a 32-bit integer from the LSBs of 32 image bytes.
 */
Status decode_size_from_lsb(DecodeInfo *decInfo)
{
    char str[32];
    int int_data = 0;

    if (fread(str, sizeof(char), 32, decInfo->fptr_stego_image) != 32)
    {
        return d_failure;
    }

    for (int i = 0; i < 32; i++)
    {
        int_data = int_data | ((str[i] & 0x01) << (31 - i));
    }

    decInfo->int_data = int_data;
    return d_success;
}

/*
 * Decode the secret data, eight image bytes per output byte, writing
 * each decoded byte to the output file. Every read and write is checked.
 */
Status decode_data_from_image(int size, DecodeInfo *decInfo)
{
    for (int i = 0; i < size; i++)
    {
        if (fread(decInfo->image_data, sizeof(char), 8,
                  decInfo->fptr_stego_image) != 8)
        {
            return d_failure;
        }

        decode_byte_from_lsb(decInfo->image_data, decInfo);

        decInfo->decoded_byte = &(decInfo->one_byte);

        if (fwrite(decInfo->decoded_byte, sizeof(char), 1,
                   decInfo->fptr_decoded_file) != 1)
        {
            return d_failure;
        }
    }
    return d_success;
}

/* Decode the extension size into extn_size. */
Status decode_extn_size(DecodeInfo *decInfo)
{
    if (decode_size_from_lsb(decInfo) != d_success)
    {
        return d_failure;
    }
    decInfo->extn_size = decInfo->int_data;
    return d_success;
}

/*
 * Decode the secret file extension. The number of characters is taken
 * from the previously decoded extn_size and clamped to the buffer so a
 * corrupt or malicious size can never overflow extn_decoded_file.
 */
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    int size = decInfo->extn_size;

    // Guard against a corrupt or hostile extension size
    if (size < 0 || size > MAX_FILE_SUFFIX - 1)
    {
        size = MAX_FILE_SUFFIX - 1;
    }

    for (int i = 0; i < size; i++)
    {
        if (fread(decInfo->image_data, sizeof(char), 8,
                  decInfo->fptr_stego_image) != 8)
        {
            return d_failure;
        }
        decode_byte_from_lsb(decInfo->image_data, decInfo);
        decInfo->extn_decoded_file[i] = decInfo->one_byte;
    }
    decInfo->extn_decoded_file[size] = '\0';

    return d_success;
}

/* Decode the secret file size into size_decoded_file. */
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    if (decode_size_from_lsb(decInfo) != d_success)
    {
        return d_failure;
    }
    decInfo->size_decoded_file = decInfo->int_data;
    return d_success;
}

/* Decode the secret file data into the output file. */
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    return decode_data_from_image((int)decInfo->size_decoded_file, decInfo);
}

/*
 * Decode and verify the magic string. The image pointer is positioned
 * just past the 54-byte header first. Decoding only continues if the
 * decoded marker matches MAGIC_STRING.
 */
Status decode_magic_string(FILE *fptr, const char *magic_string, DecodeInfo *decInfo)
{
    int size = strlen(magic_string);

    if (fseek(fptr, 54, SEEK_SET) != 0)
    {
        return d_failure;
    }

    // The decoded marker plus its null terminator must fit in the buffer
    if (size > MAGIC_STR_SIZE - 1)
    {
        return d_failure;
    }

    for (int i = 0; i < size; i++)
    {
        if (fread(decInfo->image_data, sizeof(char), 8,
                  decInfo->fptr_stego_image) != 8)
        {
            return d_failure;
        }
        decode_byte_from_lsb(decInfo->image_data, decInfo);
        decInfo->magic_str[i] = decInfo->one_byte;
    }
    decInfo->magic_str[size] = '\0';

    if (strcmp(magic_string, decInfo->magic_str) == 0)
    {
        return d_success;
    }
    else
    {
        return d_failure;
    }
}

/*
 * Drive the full decoding workflow. Each step is checked and the open
 * files are closed before returning on both the success and failure
 * paths so no descriptor is ever leaked.
 */
Status do_decoding(DecodeInfo *decInfo)
{
    /* Make sure every pointer starts NULL so cleanup is always safe. */
    decInfo->fptr_stego_image = NULL;
    decInfo->fptr_decoded_file = NULL;

    if (open_files_decode(decInfo) != d_success)
    {
        printf("Failed to open the required files\n");
        close_decode_files(decInfo);
        return d_failure;
    }
    printf("Successfully opened all the required files\n");

    if (decode_magic_string(decInfo->fptr_stego_image, MAGIC_STRING, decInfo) != d_success)
    {
        printf("Failed to decode the magic string\n");
        close_decode_files(decInfo);
        return d_failure;
    }
    printf("Successfully decoded the magic string\n");

    if (decode_extn_size(decInfo) != d_success)
    {
        printf("Failed to decode the file extn size\n");
        close_decode_files(decInfo);
        return d_failure;
    }
    printf("Successfully decoded extension size\n");

    if (decode_secret_file_extn(decInfo) != d_success)
    {
        printf("Failed to decode the secret file extension\n");
        close_decode_files(decInfo);
        return d_failure;
    }
    printf("Successfully decoded the secret file extension\n");

    if (decode_secret_file_size(decInfo) != d_success)
    {
        printf("Failed to decode the secret file size\n");
        close_decode_files(decInfo);
        return d_failure;
    }
    printf("Successfully decoded the secret file size\n");

    if (decode_secret_file_data(decInfo) != d_success)
    {
        printf("Failed to decode secret data\n");
        close_decode_files(decInfo);
        return d_failure;
    }
    printf("Successfully decoded secret file data\n");

    close_decode_files(decInfo);
    return d_success;
}
