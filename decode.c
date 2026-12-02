
#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "types.h"

/* Validate command-line arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    printf("Selected for decoding\n");

    // Check whether stego image filename is provided
    if (argv[2] == NULL)
    {
        printf("ERROR: Stego image not provided\n");
        return e_failure;
    }

    // Check whether stego image has .bmp extension
    if (strstr(argv[2], ".bmp") == NULL)
    {
        printf("ERROR: Stego image must have .bmp extension\n");
        return e_failure;
    }

    // Store stego image filename
    decInfo->stego_image_fname = argv[2];

    // Store output filename
    if (argv[3] != NULL)
    {
        decInfo->output_fname = argv[3];
    }
    else
    {
        decInfo->output_fname = "decoded";
    }

    printf("Decoding arguments validated successfully\n");
    printf("Argument validation successful\n");

    return e_success;
}

/* Open stego image and output file */
Status open_decode_files(DecodeInfo *decInfo)
{
    // Open stego image in read mode
    printf("Opening stego image: %s -> ", decInfo->stego_image_fname);

    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");

    if (decInfo->fptr_stego_image == NULL)
    {
        printf("failed\n");
        perror("fopen");
        printf("ERROR: Unable to open stego image\n");
        return e_failure;
    }

    printf("successfully opened\n");

    // Open output file in write mode
    printf("Creating output file: %s -> ", decInfo->output_fname);

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");

    if (decInfo->fptr_output == NULL)
    {
        printf("failed\n");
        perror("fopen");
        printf("ERROR: Unable to create output file\n");

        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;

        return e_failure;
    }

    printf("successfully created\n");
    printf("Output file created successfully\n");

    return e_success;
}

/* Decode magic string */
Status decode_magic_string(DecodeInfo *decInfo)
{
    char magic_string[3];
    char ch;

    printf("Magic string size: 2 bytes\n");

    // Read and decode 2 characters
    for (int i = 0; i < 2; i++)
    {
        ch = 0;

        // Extract 8 bits from 8 image bytes
        for (int j = 7; j >= 0; j--)
        {
            unsigned char image_byte;

            if (fread(&image_byte, 1, 1, decInfo->fptr_stego_image) != 1)
            {
                printf("ERROR: Unable to read magic string\n");
                return e_failure;
            }

            ch = ch | ((image_byte & 1) << j);
        }

        magic_string[i] = ch;
    }

    magic_string[2] = '\0';

    // Compare decoded magic string
    if (strcmp(magic_string, MAGIC_STRING) == 0)
    {
        printf("Magic string decoded successfully\n");
        return e_success;
    }

    printf("ERROR: Magic string not found\n");
    return e_failure;
}

/* Decode secret file extension size */
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    int size = 0;

    // Read sizeof(int) encoded bytes
    for (int i = 0; i < sizeof(int); i++)
    {
        unsigned char ch = 0;

        // Extract 8 bits to form one character
        for (int j = 7; j >= 0; j--)
        {
            unsigned char image_byte;

            if (fread(&image_byte, 1, 1, decInfo->fptr_stego_image) != 1)
            {
                printf("ERROR: Unable to read extension size\n");
                return e_failure;
            }

            ch = ch | ((image_byte & 1) << j);
        }

        // Combine decoded byte into integer
        size = size | (ch << (i * 8));
    }

    printf("Secret file extension size: %d\n", size);

    // Validate extension size
    if (size <= 0 || size >= sizeof(decInfo->extn_secret_file))
    {
        printf("ERROR: Invalid extension size\n");
        return e_failure;
    }

    // Store extension size
    decInfo->size_extn = size;

    printf("Secret file extension size decoded successfully\n");

    return e_success;
}

/* Decode secret file extension */
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char ch;

    // Read extension characters one by one
    for (int i = 0; i < decInfo->size_extn; i++)
    {
        ch = 0;

        // Extract 8 bits from 8 image bytes
        for (int j = 7; j >= 0; j--)
        {
            unsigned char image_byte;

            if (fread(&image_byte, 1, 1, decInfo->fptr_stego_image) != 1)
            {
                printf("ERROR: Unable to read extension\n");
                return e_failure;
            }

            ch = ch | ((image_byte & 1) << j);
        }

        // Store decoded character
        decInfo->extn_secret_file[i] = ch;
    }

    // Add null character
    decInfo->extn_secret_file[decInfo->size_extn] = '\0';

    printf("Secret file extension: %s\n", decInfo->extn_secret_file);
    printf("Secret file extension decoded successfully\n");

    return e_success;
}

/* Decode secret file size */
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    long size = 0;

    // Read sizeof(long) encoded bytes
    for (int i = 0; i < sizeof(long); i++)
    {
        unsigned char ch = 0;

        // Extract 8 bits from 8 image bytes
        for (int j = 7; j >= 0; j--)
        {
            unsigned char image_byte;

            if (fread(&image_byte, 1, 1, decInfo->fptr_stego_image) != 1)
            {
                printf("ERROR: Unable to read secret file size\n");
                return e_failure;
            }

            ch = ch | ((image_byte & 1) << j);
        }

        // Combine decoded byte into long value
        size = size | ((long)ch << (i * 8));
    }

    // Store original secret file size
    decInfo->size_secret_file = size;

    printf("Secret file size: %ld bytes\n", decInfo->size_secret_file);
    printf("Secret file size decoded successfully\n");

    return e_success;
}

/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    unsigned char image_byte;
    char ch;

    // Read secret data based on original file size
    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        ch = 0;

        // Extract 8 bits to form one character
        for (int j = 7; j >= 0; j--)
        {
            if (fread(&image_byte, 1, 1, decInfo->fptr_stego_image) != 1)
            {
                printf("ERROR: Unable to read image data\n");
                return e_failure;
            }

            ch = ch | ((image_byte & 1) << j);
        }

        // Write decoded character into output file
        if (fwrite(&ch, 1, 1, decInfo->fptr_output) != 1)
        {
            printf("ERROR: Unable to write output file\n");
            return e_failure;
        }
    }

    printf("Secret file data decoded successfully\n");

    return e_success;
}

/* Close opened files */
void close_decode_files(DecodeInfo *decInfo)
{
    if (decInfo->fptr_stego_image != NULL)
    {
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
    }

    if (decInfo->fptr_output != NULL)
    {
        fclose(decInfo->fptr_output);
        decInfo->fptr_output = NULL;
    }

    printf("Files closed successfully\n");
}

/* Perform complete decoding */
Status do_decoding(DecodeInfo *decInfo)
{
    // Open stego image and output file
    if (open_decode_files(decInfo) == e_failure)
    {
        return e_failure;
    }

    // Skip BMP header (54 bytes)
    printf("Skipping BMP header (54 bytes) -> ");

    if (fseek(decInfo->fptr_stego_image, 54, SEEK_SET) != 0)
    {
        printf("failed\n");
        printf("ERROR: Unable to skip BMP header\n");
        close_decode_files(decInfo);
        return e_failure;
    }

    printf("successfully skipped\n");

    // Decode magic string
    if (decode_magic_string(decInfo) == e_failure)
    {
        close_decode_files(decInfo);
        return e_failure;
    }

    // Decode secret file extension size
    if (decode_secret_file_extn_size(decInfo) == e_failure)
    {
        close_decode_files(decInfo);
        return e_failure;
    }

    // Decode secret file extension
    if (decode_secret_file_extn(decInfo) == e_failure)
    {
        close_decode_files(decInfo);
        return e_failure;
    }

    // Decode secret file size
    if (decode_secret_file_size(decInfo) == e_failure)
    {
        close_decode_files(decInfo);
        return e_failure;
    }

    // Decode secret file data
    if (decode_secret_file_data(decInfo) == e_failure)
    {
        close_decode_files(decInfo);
        return e_failure;
    }

    // Close files
    close_decode_files(decInfo);

    printf("Decoding completed successfully\n");

    return e_success;
}
