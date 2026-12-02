#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"

/* Get image size for BMP */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;

    // Move to byte 18 to read width
    if(fseek(fptr_image, 18, SEEK_SET) != 0)
    {
        return 0;
    }

    // Read width
    if(fread(&width, sizeof(width), 1, fptr_image) != 1)
    {
        return 0;
    }

    // Read height
    if(fread(&height, sizeof(height), 1, fptr_image) != 1)
    {
        return 0;
    }

    printf("width = %u\n", width);
    printf("height = %u\n", height);

    // Calculate image capacity
    return width * height * 3;
}

/* Get secret file size */
long get_file_size(FILE *fptr)
{
    long file_size;

    // Move file pointer to end
    if(fseek(fptr, 0, SEEK_END) != 0)
    {
        return -1;
    }

    // Get file size
    file_size = ftell(fptr);

    // Move file pointer back to beginning
    rewind(fptr);

    return file_size;
}

/* Check operation type */
OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1], "-e") == 0)
    {
        printf("Selected Encoding\n");
        return e_encode;
    }
    else if(strcmp(argv[1], "-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}

/* Validate encoding arguments */
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    char *ptr;

    // Validate source image
    if(argv[2] == NULL)
    {
        return e_failure;
    }

    ptr = strrchr(argv[2], '.');

    if(ptr != NULL && strcmp(ptr, ".bmp") == 0)
    {
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }

    // Validate secret file
    if(argv[3] == NULL)
    {
        return e_failure;
    }

    ptr = strrchr(argv[3], '.');

    if(ptr != NULL && strcmp(ptr, ".txt") == 0)
    {
        encInfo->secret_fname = argv[3];

        // Store secret file extension
        strcpy(encInfo->extn_secret_file, ptr);
    }
    else
    {
        return e_failure;
    }

    // Validate destination image
    if(argv[4] == NULL)
    {
        encInfo->stego_image_fname = "default.bmp";
    }
    else
    {
        ptr = strrchr(argv[4], '.');

        if(ptr != NULL && strcmp(ptr, ".bmp") == 0)
        {
            encInfo->stego_image_fname = argv[4];
        }
        else
        {
            return e_failure;
        }
    }

    // Prevent source and destination from being the same
    if(strcmp(encInfo->src_image_fname, encInfo->stego_image_fname) == 0)
    {
        printf("ERROR: Source and destination images cannot be same\n");
        return e_failure;
    }

    printf("Encoding arguments validated successfully\n");

    return e_success;
}

/* Open input and output files */
Status open_files(EncodeInfo *encInfo)
{
    // Open source image
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");

    if(encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);
        return e_failure;
    }

    printf("Opening source image: %s -> successfully opened\n",
           encInfo->src_image_fname);

    // Open secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");

    if(encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);
        fclose(encInfo->fptr_src_image);
        encInfo->fptr_src_image = NULL;

        return e_failure;
    }

    printf("Opening secret file: %s -> successfully opened\n", encInfo->secret_fname);

    // Open destination image
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");

    if(encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);

        encInfo->fptr_src_image = NULL;
        encInfo->fptr_secret = NULL;

        return e_failure;
    }

    printf("Creating output file: %s -> successfully created\n", encInfo->stego_image_fname);
    printf("Output file created successfully\n");

    return e_success;
}

/* Close all opened files */
static void close_files(EncodeInfo *encInfo)
{
    if(encInfo->fptr_src_image != NULL)
    {
        fclose(encInfo->fptr_src_image);
        encInfo->fptr_src_image = NULL;
    }

    if(encInfo->fptr_secret != NULL)
    {
        fclose(encInfo->fptr_secret);
        encInfo->fptr_secret = NULL;
    }

    if(encInfo->fptr_stego_image != NULL)
    {
        fclose(encInfo->fptr_stego_image);
        encInfo->fptr_stego_image = NULL;
    }
}

/* Perform encoding */
Status do_encoding(EncodeInfo *encInfo)
{
    // Open files
    if(open_files(encInfo) == e_failure)
    {
        printf("ERROR: Unable to open files\n");
        return e_failure;
    }

    // Check image capacity
    if(check_capacity(encInfo) == e_failure)
    {
        printf("ERROR: Insufficient image capacity\n");
        close_files(encInfo);
        return e_failure;
    }

    // Copy BMP header
    if(copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        printf("ERROR: Unable to copy BMP header\n");
        close_files(encInfo);
        return e_failure;
    }

    // Encode magic string
    if(encode_magic_string("#*", encInfo) == e_failure)
    {
        printf("ERROR: Unable to encode magic string\n");
        close_files(encInfo);
        return e_failure;
    }

    printf("Magic string size: 2 bytes\n");
    printf("Magic string encoded successfully\n");

    // Encode secret file extension size
    if(encode_secret_file_extn_size(encInfo) == e_failure)
    {
        printf("ERROR: Unable to encode extension size\n");
        close_files(encInfo);
        return e_failure;
    }

    printf("Secret file extension size: %zu\n", strlen(encInfo->extn_secret_file));
    printf("Secret file extension size encoded successfully\n");

    // Encode secret file extension
    if(encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_failure)
    {
        printf("ERROR: Unable to encode extension\n");
        close_files(encInfo);
        return e_failure;
    }

    printf("Secret file extension encoded successfully\n");

    // Encode secret file size
    if(encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_failure)
    {
        printf("ERROR: Unable to encode secret file size\n");
        close_files(encInfo);
        return e_failure;
    }

    printf("Secret file size encoded successfully\n");

    // Encode secret file data
    if(encode_secret_file_data(encInfo) == e_failure)
    {
        printf("ERROR: Unable to encode secret file data\n");
        close_files(encInfo);
        return e_failure;
    }

    printf("Secret file data encoded successfully\n");

    // Copy remaining image data
    if(copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        printf("ERROR: Unable to copy remaining image data\n");
        close_files(encInfo);
        return e_failure;
    }

    printf("Remaining image data copied successfully\n");

    close_files(encInfo);

    printf("Encoding completed successfully\n");

    return e_success;
}

/* Check image capacity */
Status check_capacity(EncodeInfo *encInfo)
{
    // Get source image capacity
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    if(encInfo->image_capacity == 0)
    {
        return e_failure;
    }

    printf("Get the source image capacity: %u\n", encInfo->image_capacity);

    // Get secret file size
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    if(encInfo->size_secret_file < 0)
    {
        return e_failure;
    }

    printf("Get the secret file size: %ld\n", encInfo->size_secret_file);

    // Calculate required image capacity in bits
    unsigned long long required_capacity = (2 + sizeof(int) + strlen(encInfo->extn_secret_file) + sizeof(long) + encInfo->size_secret_file) * 8;

    printf("Required capacity: %llu\n", required_capacity);

    // Compare available and required capacity
    if(encInfo->image_capacity >= required_capacity)
    {
        printf("Image has sufficient capacity\n");
        return e_success;
    }
    else
    {
        printf("Image does not have sufficient capacity\n");
        return e_failure;
    }
}

/* Copy BMP header */
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char temp_arr[54];

    // Move source image pointer to beginning
    rewind(fptr_src_image);

    // Read 54 bytes from source image
    if(fread(temp_arr, sizeof(char), 54, fptr_src_image) != 54)
    {
        return e_failure;
    }

    printf("Header read successfully\n");

    // Write 54 bytes to destination image
    if(fwrite(temp_arr, sizeof(char), 54, fptr_dest_image) != 54)
    {
        return e_failure;
    }

    printf("Header copied successfully\n");

    // Validate file pointer positions
    if(ftell(fptr_src_image) == ftell(fptr_dest_image))
    {
        printf("Header position verified successfully\n");
        return e_success;
    }

    return e_failure;
}

/* Encode magic string */
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    int len = strlen(magic_string);
    char image_buffer[8];

    for(int i = 0; i < len; i++)
    {
        // Read 8 bytes from source image
        if(fread(image_buffer, sizeof(char), 8, encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }

        // Encode one character into 8 image bytes
        if(encode_byte_to_lsb(magic_string[i], image_buffer) == e_failure)
        {
            return e_failure;
        }

        // Write modified 8 bytes into destination image
        if(fwrite(image_buffer, sizeof(char), 8, encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }

    return e_success;
}

/* Encode one character into LSB of 8 image bytes */
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    for(int i = 0; i < 8; i++)
    {
        // Extract one bit from secret character
        int bit = (data >> (7 - i)) & 1;

        // Clear the LSB
        image_buffer[i] = image_buffer[i] & 0xFE;

        // Insert the secret bit
        image_buffer[i] = image_buffer[i] | bit;
    }

    return e_success;
}

/* Encode multiple bytes into LSB */
Status encode_size_to_lsb(char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image)
{
    char image_buffer[8];

    for(int i = 0; i < size; i++)
    {
        // Read 8 bytes from source image
        if(fread(image_buffer, sizeof(char), 8, fptr_src_image) != 8)
        {
            return e_failure;
        }

        // Encode one byte of information
        if(encode_byte_to_lsb(data[i], image_buffer) == e_failure)
        {
            return e_failure;
        }

        // Write modified 8 bytes to destination image
        if(fwrite(image_buffer, sizeof(char), 8, fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }

    return e_success;
}

/* Encode secret file extension size */
Status encode_secret_file_extn_size(EncodeInfo *encInfo)
{
    int extn_size;

    // Calculate extension length
    extn_size = strlen(encInfo->extn_secret_file);

    // Encode extension size into image
    if(encode_size_to_lsb((char *)&extn_size, sizeof(extn_size), encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    return e_success;
}

/* Encode secret file extension */
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    char image_buffer[8];

    for(int i = 0; file_extn[i] != '\0'; i++)
    {
        // Read 8 bytes from source image
        if(fread(image_buffer, sizeof(char), 8, encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }

        // Encode extension character
        if(encode_byte_to_lsb(file_extn[i], image_buffer) == e_failure)
        {
            return e_failure;
        }

        // Write modified image bytes
        if(fwrite(image_buffer, sizeof(char), 8, encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }

    return e_success;
}

/* Encode secret file size */
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    // Encode file size into image
    if(encode_size_to_lsb((char *)&file_size, sizeof(file_size), encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_failure)
    {
        return e_failure;
    }

    return e_success;
}

/* Encode secret file data into image */
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char ch;
    char image_buffer[8];

    // Read secret file one character at a time
    while(fread(&ch, sizeof(char), 1, encInfo->fptr_secret) == 1)
    {
        // Read 8 bytes from source image
        if(fread(image_buffer, sizeof(char), 8, encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }

        // Encode secret character into image
        if(encode_byte_to_lsb(ch, image_buffer) == e_failure)
        {
            return e_failure;
        }

        // Write modified image bytes
        if(fwrite(image_buffer, sizeof(char), 8, encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }

    // Check whether secret file ended normally
    if(ferror(encInfo->fptr_secret))
    {
        return e_failure;
    }

    return e_success;
}

/* Copy remaining image data */
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    // Read remaining bytes from source image
    while(fread(&ch, sizeof(char), 1, fptr_src) == 1)
    {
        // Copy each byte into destination image
        if(fwrite(&ch, sizeof(char), 1, fptr_dest) != 1)
        {
            return e_failure;
        }
    }

    if(ferror(fptr_src))
    {
        return e_failure;
    }

    return e_success;
}
