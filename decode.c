#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "decode.h"
#include "types.h"
#include "common.h"

// Function definition for read and validate decode args
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (argv[2] != NULL && strcmp(strstr(argv[2], "."), ".bmp") == 0)
    {
        decInfo->stego_image_fname = argv[2];
    }
    else
    {
        return d_failure;
    }
    if (argv[3] != NULL)
    {
        decInfo->secret_fname = argv[3];
    }
    else
    {
        decInfo->secret_fname = "output.txt";
    }
    return d_success;
}

// Function definition for open files for decoding
Status open_files_for_decoding(DecodeInfo *decInfo)
{
    // Stego Image file
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r");

    // Do Error handling
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return d_failure;
    }
    // Dest file
    decInfo->fptr_secret = fopen(decInfo->secret_fname, "w");

    // Do Error handling
    if (decInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->secret_fname);
        return d_failure;
    }

    // If no failure then return e_success
    return d_success;
}

// Function definition for decode magic string
Status decode_magic_string(DecodeInfo *decInfo)
{
    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);
    int i = strlen(MAGIC_STRING);

    decInfo->magic_string_data = malloc(strlen(MAGIC_STRING) + 1);
    decode_data_from_image(strlen(MAGIC_STRING), decInfo->fptr_stego_image, decInfo);

    decInfo->magic_string_data[i] = '\0';

    if (strcmp(decInfo->magic_string_data, MAGIC_STRING) == 0)
    {
        return d_success;
    }
    else
    {
        return d_failure;
    }
}

// Function definition for decoding data fom image
Status decode_data_from_image(int size, FILE *fptr_stego_image, DecodeInfo *decInfo)
{
    int i;
    char str[8];
    for (int i = 0; i < size; i++)
    {
        fread(str, 8, sizeof(char), fptr_stego_image);
        decode_byte_from_lsb(&decInfo->magic_string_data[i], str);
    }
    return d_success;
}

// Function definition for decode byte from lsb
Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    int bit = 7;
    unsigned char ch = 0x00;
    for (int i = 0; i < 8; i++)
    {
        ch = ((image_buffer[i] & 0x01) << bit--) | ch;
    }
    *data = ch;
    return d_success;
}

// Function definition for decode file extn size
Status decode_file_extn_size(int size, FILE *fptr_stego_image)
{
    char str[32];
    int length;

    fread(str, 32, sizeof(char), fptr_stego_image);
    decode_size_from_lsb(str, &length);

    if (length == size)
        return d_success;
    else
        return d_failure;
}

// Function definition decode size from lsb
Status decode_size_from_lsb(char *buffer, int *size)
{
    int j = 31;
    int num = 0x00;
    for (int i = 0; i < 32; i++)
    {
        num = ((buffer[i] & 0x01) << j--) | num;
    }
    *size = num;
}

// Function definition for decode secret file extn
Status decode_secret_file_extn(char *file_extn, DecodeInfo *decInfo)
{
    file_extn = ".txt";
    int i = strlen(file_extn);
    decInfo->dec_extn_secret_file = malloc(i + 1);
    decode_extn_data_from_image(strlen(file_extn), decInfo->fptr_stego_image, decInfo);

    decInfo->dec_extn_secret_file[i] = '\0';

    if (strcmp(decInfo->dec_extn_secret_file, file_extn) == 0)
        return d_success;
    else
        return d_failure;
}

// Function definition decode extension data from image
Status decode_extn_data_from_image(int size, FILE *fptr_stego_image, DecodeInfo *decInfo)
{
    for (int i = 0; i < size; i++)
    {
        fread(decInfo->stego_image_fname, 8, 1, fptr_stego_image);
        decode_byte_from_lsb(&decInfo->dec_extn_secret_file[i], decInfo->stego_image_fname);
    }
    return d_success;
}

// Function definition for decode secret file size
Status decode_secret_file_size(int file_size, DecodeInfo *decInfo)
{
    char str[32];
    fread(str, 32, sizeof(char), decInfo->fptr_stego_image);
    decode_size_from_lsb(str, &file_size);
    decInfo->size_secret_file = file_size;
    // printf("%d\n", file_size);

    return d_success;
}

// Function definition for decode secret file data
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char ch;
    for (int i = 0; i < decInfo->size_secret_file; i++)
    {
        fread(decInfo->stego_image_fname, 8, sizeof(char), decInfo->fptr_stego_image);
        decode_byte_from_lsb(&ch, decInfo->stego_image_fname);
        fputc(ch, decInfo->fptr_secret);
    }
    return d_success;
}

// Function definition for do decoding
Status do_decoding(DecodeInfo *decInfo)
{
    // call rest of the encoding function here
    if (open_files_for_decoding(decInfo) == d_success)
    {
        printf("Open file is successfull\n");
        printf("Started Decoding.....\n");
        if (decode_magic_string(decInfo) == d_success)
        {
            printf("Successfully Decoded magic string\n");
            if (decode_file_extn_size(strlen(".txt"), decInfo->fptr_stego_image) == d_success)
            {
                printf("Succesfully Decoded file extension size \n");
                if (decode_secret_file_extn(decInfo->dec_extn_secret_file, decInfo) == d_success)
                {
                    printf("Secret File Extension Decoded Succesfully\n");
                    if (decode_secret_file_size(decInfo->size_secret_file, decInfo) == d_success)
                    {
                        printf("Decoded secret file size successfully\n");
                        if (decode_secret_file_data(decInfo) == d_success)
                        {
                            printf("Decoded secret data Succuessfully\n");
                        }
                        else
                        {
                            printf("Decoding of secret file data is a failure\n");
                            return d_failure;
                        }
                    }
                    else
                    {
                        printf("Decode of secret file size is a failure\n");
                        return d_failure;
                    }
                }
                else
                {
                    printf("Decode of Secret file extension is a failure\n");
                    return d_failure;
                }
            }
            else
            {
                printf("Decoded of file extension size is a failure\n");
                return d_failure;
            }
        }
        else
        {
            printf("Decoding of magic string is a failure\n");
            return d_failure;
        }
    }
    else
    {
        printf("Open files is a failure\n");
        return d_failure;
    }
    return d_success;
}