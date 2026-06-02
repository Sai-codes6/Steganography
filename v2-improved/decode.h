#ifndef DECODE_H
#define DECODE_H

#include <stdio.h>   // FILE is used directly in the structure below
#include "types.h"   // Contains user defined types

/*
 * Structure to store information required for decoding a secret file
 * from a stego image. Information about the output and the intermediate
 * data is also stored here.
 */

#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)

/*
 * Room for a 4-character extension and a 2-character magic string, each
 * with space for a terminating null byte. The original sizes left no
 * room for the null terminator that the code then wrote.
 */
#define MAX_FILE_SUFFIX 5
#define MAGIC_STR_SIZE 3

typedef struct _DecodeInfo
{
    /* Stego Image Info */
    char *stego_image_fname;                    // address of the stego bmp file name
    FILE *fptr_stego_image;                     // handle to the stego bmp file
    char image_data[MAX_IMAGE_BUF_SIZE];        // buffer for 8 bytes read from the stego image

    /* Decoded File Info */
    char *decoded_file_fname;                   // address of the output text file name
    FILE *fptr_decoded_file;                    // handle to the output text file
    char magic_str[MAGIC_STR_SIZE];             // decoded magic string
    char one_byte;                              // one decoded byte of character data
    char *decoded_byte;                         // address of one_byte
    int int_data;                               // decoded integer value
    int extn_size;                              // size of the decoded file's extension
    char extn_decoded_file[MAX_FILE_SUFFIX];    // decoded file extension
    long size_decoded_file;                     // size of the decoded file

} DecodeInfo;


/* Decoding function prototypes */

/* Check operation type */
OperationType check_operation_type(char *argv[], int argc);

/* Read and validate decode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Get file pointers for i/p and o/p files */
Status open_files_decode(DecodeInfo *decInfo);

/* Close any open file pointers held by decInfo */
void close_decode_files(DecodeInfo *decInfo);

/* Extract the magic string */
Status decode_magic_string(FILE *fptr, const char *magic_string, DecodeInfo *decInfo);

/* Decode the extension size */
Status decode_extn_size(DecodeInfo *decInfo);

/* Decode the secret file extension */
Status decode_secret_file_extn(DecodeInfo *decInfo);

/* Decode the secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo);

/* Decode the secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo);

/* Decode "size" bytes of data from the image */
Status decode_data_from_image(int size, DecodeInfo *decInfo);

/* Decode a single byte from the LSBs of an 8-byte image buffer */
Status decode_byte_from_lsb(char *image_buffer, DecodeInfo *decInfo);

/* Decode a 32-bit integer from 32 image bytes */
Status decode_size_from_lsb(DecodeInfo *decInfo);

#endif
