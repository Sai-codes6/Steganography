#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

/*
 * Print the usage banner. Kept in one place so the encode and decode
 * paths describe the program the same way.
 */
static void print_usage(void)
{
    printf("*******************************Usage*******************************\n");
    printf("Encoding: ./stego -e <source.bmp> <secret.txt> [output.bmp]\n");
    printf("Decoding: ./stego -d <stego.bmp> [decode.txt]\n");
}

/*
 * Determine the requested operation from the command line.
 * argc is checked first so argv[1] is never dereferenced when it is
 * absent, which is what made the original build crash on no arguments.
 */
OperationType check_operation_type(char *argv[], int argc)
{
    if (argc < 2 || argv[1] == NULL)
    {
        return e_unsupported;
    }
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

int main(int argc, char *argv[])
{
    OperationType op = check_operation_type(argv, argc);

    if (op == e_encode)
    {
        EncodeInfo encInfo;
        printf("****************Selected Encoding****************\n");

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
                return 1;
            }
        }
        else
        {
            printf("Failed to validate the arguments\n");
            print_usage();
            return 1;
        }
    }
    else if (op == e_decode)
    {
        DecodeInfo decInfo;
        printf("****************Selected Decoding****************\n");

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
                return 1;
            }
        }
        else
        {
            printf("Failed to validate the arguments\n");
            print_usage();
            return 1;
        }
    }
    else
    {
        printf("Invalid Option\n");
        print_usage();
        return 1;
    }

    return 0;
}
