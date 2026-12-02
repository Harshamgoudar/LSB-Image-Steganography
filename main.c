
#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

int main(int argc, char *argv[])
{
    EncodeInfo encInfo = {0};
    DecodeInfo decInfo = {0};

    // Check minimum arguments
    if(argc < 2)
    {
        printf("ERROR: Insufficient arguments\n");
        printf("Usage: ./a.out -e <src.bmp> <secret.txt> [dest.bmp]\n");
        return 1;
    }

    OperationType op_type;

    op_type = check_operation_type(argv);

    if(op_type == e_encode)
    {
        printf("Selected for encoding\n");

        // Check minimum encoding arguments
        if(argc < 4)
        {
            printf("ERROR: Insufficient arguments\n");
            printf("Usage: ./a.out -e <src.bmp> <secret.txt> [dest.bmp]\n");
            return 1;
        }

        // Validate encoding arguments
        if(read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
            printf("Argument validation successful\n");

            // Start encoding process
            if(do_encoding(&encInfo) == e_success)
            {
                printf("Encoding completed successfully\n");
            }
            else
            {
                printf("Encoding failed\n");
                return 1;
            }
        }
        else
        {
            printf("Argument validation failed\n");
            return 1;
        }
    }
    else if(op_type == e_decode)
    {
        printf("Selected for decoding\n");

        // Check minimum decoding arguments
        if(argc < 3)
        {
            printf("ERROR: Insufficient arguments\n");
            printf("Usage: ./a.out -d <stego.bmp> [output.txt]\n");
            return 1;
        }

        // Validate decoding arguments
        if(read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            printf("Decoding argument validation successful\n");

            // Start decoding process
            if(do_decoding(&decInfo) == e_success)
            {
                printf("Decoding completed successfully\n");
            }
            else
            {
                printf("Decoding failed\n");
                return 1;
            }
        }
        else
        {
            printf("Decoding argument validation failed\n");
            return 1;
        }
    }
    else
    {
        printf("Invalid operation\n");
        printf("Help menu\n");
        printf("For encoding: ./a.out -e <src.bmp> <secret.txt> [out.bmp]\n");
        printf("For decoding: ./a.out -d <stego.bmp> [output.txt]\n");
        return 1;
    }

    return 0;
}
