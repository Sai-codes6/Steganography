#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "types.h"
#include "common.h"

/*
 * read and validate the decode arguments
 * check the second and third argument
 * 2nd should be a .bmp file -> stego_image_file
 * 3rd should be a .txt file -> output_file
 */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (strcmp(strchr(argv[2], '.'), ".bmp") == 0) // checking if 3rd CLA is a .bmp file or not
    {
        decInfo->stego_image_fname = argv[2]; // if yes, storing the address of stego bmp file name in stego_image_fname
    }
    else
    {
        return d_failure;
    }

    if (argv[3] == NULL) // checking if 4th CLA is passed or not
    {
        decInfo->decoded_file_fname = "decode.txt"; // if not, storing the default name in address pointed by decoded_file_fname
    }
    else
    {
        decInfo->decoded_file_fname = argv[3]; // if passed, storing the given name in address pointed by decoded_file_fname
    }
    return d_success;
}

/*
 * get file pointer for i/p & o/p files
 * Inputs: Stego Image file   -> read mode
 * Output: Decode txt file   -> write mode
 * Return Value: d_success or d_failure, on file errors
 */
Status open_files_decode(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r"); // Stego Image file

    if (decInfo->fptr_stego_image == NULL) // Do Error handling
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);

        return d_failure;
    }

    decInfo->fptr_decoded_file = fopen(decInfo->decoded_file_fname, "w"); // Decode Text file

    if (decInfo->fptr_decoded_file == NULL) // Do Error handling
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->decoded_file_fname);

        return d_failure;
    }

    return d_success;
}

/* Decode data from image
 * Input: stego image file
 * Output: decode character data
 * Return: d_success or d_failure
 */
Status decode_data_from_image(int size, DecodeInfo *decInfo)
{
    for (int i = 0; i < size; i++) // loop till no. of character times
    {
        fread(decInfo->image_data, 8, 1, decInfo->fptr_stego_image); // reading 8 bytes from stego bmp file and storing it to image_data

        decode_byte_from_lsb(decInfo->image_data, decInfo); // function call

        decInfo->decoded_byte = &(decInfo->one_byte); // storing address of to one_byte

        fwrite(decInfo->decoded_byte, 1, 1, decInfo->fptr_decoded_file); // storing 1 bytes of decoded data into decoded file
    }
    return d_success;
}

/* Decode byte from lsb
 * Input: image buffer & decodeInfo structure
 * Output: decodes 1 byte of secret data from 8 bytes of stego image data from the LSB
 */
Status decode_byte_from_lsb(char *image_buffer, DecodeInfo *decInfo)
{
    char data = 0x00;
    for (int i = 0; i < 8; i++)
    {
        data = data << 1;
        data = data | image_buffer[i] & 0x01; // logic to decode
    }

    decInfo->one_byte = data; // storing 1 byte of decoded character data to one_byte
}

/* Decode integer data
 * Input: stego image file
 * Output: Decodes 4 byte of secret data from 32 bytes of stego image data into the LSB
 * Return: d_success or d_failure
 */
Status decode_size_from_lsb(DecodeInfo *decInfo)
{
    char str[32]; // declaring char array

    int int_data = 0;

    fread(str, 32, 1, decInfo->fptr_stego_image); // reading 32 bytes from stego bmp file and storing to str

    for (int i = 0; i < 32; i++)
    {
        //printf("image: %hhx\n", str[i]);
        int_data = int_data | ((str[i] & 0x01) << (31 - i));// logic to decode
       // printf("before int data: %d\n", int_data);
        //int_data = int_data << (31 - i);
        //printf("int_data: %d\n", int_data);
    }

    decInfo->int_data = int_data; // storing 4 bytes of decoded integer data into int_data
}

/* Decode file extenstion size from stego image
 * Input: File info of stego image and output file
 * Output: Decode the extenstion size from stego image and store in image_data_size
 * Return: d_success or d_failure
 */

Status decode_extn_size(DecodeInfo *decInfo)
{
    decode_size_from_lsb(decInfo); // function call

    decInfo->extn_size = decInfo->int_data; // storing extension size in extn_size

    return d_success;
}

/* Decode file extenstion from stego image
 * Input: Extenstion Size and File info of stego image
 * Output: decodes the extenion of the file to be decoded and also checks if the
           extension matches with the user suggested file name.
 * Return: d_success or d_failure
 */
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    int size = 4;

    for (int i = 0; i < size; i++)
    {
        fread(decInfo->image_data, 8, 1, decInfo->fptr_stego_image); // reading 8 bytes from Stego image

        decode_byte_from_lsb(decInfo->image_data, decInfo); // decoding 1 byte

        decInfo->extn_decoded_file[i] = decInfo->one_byte; // storing the decoded byte in extn_decoded_file
    }
    decInfo->extn_decoded_file[size] = '\0'; // adding null character at the end

    if (strcmp(strstr(decInfo->decoded_file_fname, "."), decInfo->extn_decoded_file) == 0) // checking if extension matches with user suggested file name
    {
        return d_success;
    }
    else // if extension does not matches, assigning default file name
    {
        decInfo->decoded_file_fname = "decode.txt";

        decInfo->fptr_decoded_file = fopen(decInfo->decoded_file_fname, "w");

        return d_success;
    }
}

/* Decode file size from stego image
 * Input: FILE info of stego image and output file
 * Output: Decodes the file image and store in image_data_size
 * Return: d_success or d_failure
 */
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    decode_size_from_lsb(decInfo); // function call

    decInfo->size_decoded_file = decInfo->int_data; // storing size of the file in size_decoded_file
    //printf("Size: %d\n", decInfo->size_decoded_file);

    return d_success;
}

/* Decode file data from stego image
 * Input: FILE info of stego image and output decode file
 * Output: Write decode data in the output file
 * Return: d_success or d_failure
 */
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    decode_data_from_image(decInfo->size_decoded_file, decInfo); // function call

    return d_success;
}

/* decode magic string from stego image
 * input : magic string and file info of input output
 * output : proceed decoding if magic string is found or else stop decoding
 * return : d_success or d_failure
 */
Status decode_magic_string(FILE *fptr, char *magic_string, DecodeInfo *decInfo)
{
    fseek(fptr, 54, SEEK_SET); // moving FILE pointer to 54th position from beginning
    int size = strlen(magic_string);

    for (int i = 0; i < size; i++)
    {
        fread(decInfo->image_data, 8, 1, decInfo->fptr_stego_image); // reading 8 bytes from Stego image

        decode_byte_from_lsb(decInfo->image_data, decInfo); // decoding 1 byte

        decInfo->magic_str[i] = decInfo->one_byte; // storing the decoded byte in magic_str
        decInfo->magic_str[i + 1] = '\0';          // adding null character at the end
    }
    if (strcmp(magic_string, decInfo->magic_str) == 0) // validating magic string
    {
        return d_success;
    }
    else
    {
        return d_failure;
    }
}

/* Decoding stego image to another file
 * Input: File info of stego image and output file
 * Output: Decoded message copied in output file
 * Return: d_success or d_failure, on file error
 */
Status do_decoding(DecodeInfo *decInfo)
{
    // open all the required files
    if (open_files_decode(decInfo) == d_success)
    {
        printf("Successfully opened all the required files\n");
        // decode magic string
        if (decode_magic_string(decInfo->fptr_stego_image, MAGIC_STRING, decInfo) == d_success)
        {
            printf("Successfully decoded the magic string\n");
            // Decoding Output File Extenstion Size
            if (decode_extn_size(decInfo) == d_success)
            {
                printf("Successfully decoded extension size\n");
                // decode secret file extension size
                if (decode_secret_file_extn(decInfo) == d_success)
                {
                    printf("Successfully decoded the secret file extension\n");
                    // decode secret file size
                    if (decode_secret_file_size(decInfo) == d_success)
                    {
                        printf("Successfully decoded the secret file size\n");
                        // decode secret file size
                        if (decode_secret_file_data(decInfo) == d_success)
                        {
                            printf("Successfully decoded secret file data\n");
                        }
                        else
                        {
                            printf("Failed to decode secret data\n");
                            return d_failure;
                        }
                    }
                    else
                    {
                        printf("Failed to decode the secret file size\n");
                        return d_failure;
                    }
                }
                else
                {
                    printf("Failed to decode the secret file extension\n");
                    return d_failure;
                }
            }
            else
            {
                printf("Failed to decode the file extn size\n");
                return d_failure;
            }
        }
        else
        {
            printf("Failed to decode the magic string\n");
            return d_failure;
        }
    }
    else
    {
        printf("Failed to open the required files\n");
        return d_failure;
    }
    return d_success;
}
