#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

int main(int argc, char *argv[])
{
    //check operation type -> -e or -d
    if (check_operation_type(argv) == e_encode)
    {
        EncodeInfo encInfo;
        printf("****************Selected Encoding****************\n");
        //validate the encode arguments
        if (read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
            printf("Read and validate argument is successful\n");
            if (do_encoding(&encInfo) == e_success)
            {
                printf("Successfully Completed Encoding\n");
            }
            else
            {
                printf("Failed to do the Encoding\n");
            }
        }
        else
        {
            printf("Failed to validate the arguments\n");
        }
    }
    else if (check_operation_type(argv) == e_decode)
    {
        DecodeInfo decInfo;
        printf("****************Selected Decoding****************\n");
        //validate the decode arguments
        if (read_and_validate_decode_args(argv, &decInfo) == d_success)
        {
            printf("Read and validate argument is successful\n");
            if (do_decoding(&decInfo) == d_success)
            {
                printf("Successfully Completed Decoding\n");
            }
            else
            {
                printf("Failed to do the Decoding\n");
            }
        }
        else
        {
            printf("Failed to validate the arguments\n");
        }
    }
    else
    {
        printf("Invalid Option\n");
        printf("*******************************Usage*******************************\n");
        printf("Encoding: ./a.out -e beautiful.bmp secret.txt stego.bmp\n");
        printf("Decoding: ./a.out -d stego.bmp decode.txt\n");
    }
    return 0;
}

/* check the operation type 
 * e for encoding
 * d for decoding
*/
OperationType check_operation_type(char *argv[])
{
    //./a.out -e beautiful.bmp secret.txt stego.bmp
    if (strcmp(argv[1], "-e") == 0)
    {
        return e_encode;
    }
    else if (strcmp(argv[1], "-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}