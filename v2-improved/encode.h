#ifndef ENCODE_H
#define ENCODE_H

#include <stdio.h>   // FILE is used directly in the structure below
#include "types.h"   // Contains user defined types

/*
 * Structure to store information required for
 * encoding a secret file into a source image.
 * Information about the output and the intermediate
 * data is also stored here.
 */

#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)

/*
 * Room for an extension such as ".txt" plus a terminating null byte.
 * The original code used 4 here, which left no space for the null
 * terminator and made the buffer easy to overflow.
 */
#define MAX_FILE_SUFFIX 5

typedef struct _EncodeInfo
{
    /* Source Image info */
    char *src_image_fname;
    FILE *fptr_src_image;
    uint image_capacity;
    uint bits_per_pixel;
    char image_data[MAX_IMAGE_BUF_SIZE];

    /* Secret File Info */
    char *secret_fname;
    FILE *fptr_secret;
    char extn_secret_file[MAX_FILE_SUFFIX];
    char secret_data[MAX_SECRET_BUF_SIZE];
    long size_secret_file;

    /* Stego Image Info */
    char *stego_image_fname;
    FILE *fptr_stego_image;

} EncodeInfo;


/* Encoding function prototypes */

/* Check operation type */
OperationType check_operation_type(char *argv[], int argc);

/* Read and validate encode args from argv */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo);

/* Perform the encoding */
Status do_encoding(EncodeInfo *encInfo);

/* Get file pointers for i/p and o/p files */
Status open_files(EncodeInfo *encInfo);

/* Close any open file pointers held by encInfo */
void close_encode_files(EncodeInfo *encInfo);

/* Check capacity */
Status check_capacity(EncodeInfo *encInfo);

/* Get image size */
uint get_image_size_for_bmp(FILE *fptr_image);

/* Get file size */
long get_file_size(FILE *fptr);

/* Copy bmp image header */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image);

/* Store magic string */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo);

/* Encode the secret file extension */
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo);

/* Encode the secret file size */
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo);

/* Encode the secret file data */
Status encode_secret_file_data(EncodeInfo *encInfo);

/* Encode "size" bytes of data into the image LSBs */
Status encode_data_to_image(const char *data, int size, EncodeInfo *encInfo);

/* Encode a single byte into the LSBs of an 8-byte image buffer */
Status encode_byte_to_lsb(char data, char *image_buffer);

/* Encode a 32-bit size value into 32 image bytes */
Status encode_size(int size, EncodeInfo *encInfo);

/* Encode a 32-bit size value into the LSBs of a 32-byte buffer */
Status encode_size_to_lsb(char *image_buffer, int size);

/* Copy the remaining image bytes from source to stego after encoding */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest);

#endif
