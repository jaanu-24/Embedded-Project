#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include "common.h"

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);
    printf("Current position : %ld\n", ftell(fptr_image));

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);
    printf("Current position : %ld\n", ftell(fptr_image));

    // Return image capacity
    return width * height * 3;
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status read_and_validate_encode_args(char **argv, EncodeInfo *encInfo)
{
    if (argv[2] != NULL && strcmp(strstr(argv[2], "."), ".bmp") == 0)
    {
        encInfo->src_image_fname = argv[2];
        // printf("User has passed the Source image\n");
    }
    else
    {
        return e_failure;
    }

    if (argv[3] != NULL && strcmp(strstr(argv[3], "."), ".txt") == 0)
    {
        encInfo->secret_fname = argv[3];
        // printf("User has passed the Secret file\n");
    }
    else
    {
        return e_failure;
    }

    if (argv[4] != NULL)
    {
        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}

uint get_file_size(FILE *fptr_secret)
{
    fseek(fptr_secret, 0, SEEK_END);
    return ftell(fptr_secret);
}

Status check_capacity(EncodeInfo *encInfo)
{
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);
    if (encInfo->image_capacity > (54 + (2 + 4 + 4 + 4 + encInfo->size_secret_file) * 8))
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

Status copy_bmp_header(FILE *fptr_src_img, FILE *fptr_stego_img)
{
    char header[54];
    // printf("%ld\n", ftell(fptr_src_img));
    rewind(fptr_src_img);
    fread(header, sizeof(char), 54, fptr_src_img);
    fwrite(header, sizeof(char), 54, fptr_stego_img);
    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    unsigned int mask = 1 << 7;
    for (int i = 0; i < 8; i++)
    {
        // Data & mask will give you a bit from MSB of data
        // Bring the bit to the end of LSB by right shift
        // Clear the LSB bit from image buffer data
        // Or them togther to get the encoded data
        image_buffer[i] = (image_buffer[i] & 0xFE) | ((data & mask) >> (7 - i));
        //printf("Encoding : Image Byte %d, Bit %d\n", i, (data & mask) >> (7 - i));
        mask = mask >> 1;
    }
    return e_success;
}

Status encode_data_to_image(const char *data, int size, FILE *fptr_src_img, FILE *fptr_stego_img, EncodeInfo *encInfo)
{
    // Fetch 8 bytes each time from source image until size of data
    for (int i = 0; i < size; i++)
    {
        fread(encInfo->image_data, 8, sizeof(char), fptr_src_img);
        // Call encode_byte_to_lsb to encode the data
        encode_byte_to_lsb(data[i], encInfo->image_data);
        // After encoding write the encoded data to stego.bmp
        fwrite(encInfo->image_data, 8, sizeof(char), fptr_stego_img);
    }
    return e_success;
}

Status encode_size_to_lsb(char *image_buffer, int size)
{
    unsigned int mask = 1 << 31;
    for (int i = 0; i < 32; i++)
    {
        // Size & mask will give you a bit from MSB of data
        // Bring the bit to the end of LSB by right shift
        // Clear the LSB bit from image buffer data
        // Or them togther to get the encoded data
        image_buffer[i] = (image_buffer[i] & 0xFE) | ((size & mask) >> (31 - i));
        mask = mask >> 1;
    }
    return e_success;
}

Status encode_size(int size, FILE *fptr_src, FILE *fptr_stego)
{
    // to read 32 bytes of RGB data from beautiful.bmp
    char str[32];
    fread(str, 32, sizeof(char), fptr_src);
    // reusable function to encode the size
    encode_size_to_lsb(str, size);
    fwrite(str, 32, sizeof(char), fptr_stego);
    return e_success;
}

Status encode_magic_string(const char *magic_str, EncodeInfo *encInfo)
{
    // Call common function encode_data_to_image
    encode_data_to_image(magic_str, strlen(magic_str), encInfo->fptr_src_image, encInfo->fptr_stego_image, encInfo);
    printf("Encoded MAGIC STRING : ");
    for(int i = 0; i < strlen(MAGIC_STRING); i++)
    {
        printf("%c", MAGIC_STRING[i]);
    }
    printf("\n");
    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    file_extn = ".txt";
    encode_data_to_image(file_extn, strlen(file_extn), encInfo->fptr_src_image, encInfo->fptr_stego_image, encInfo);
    return e_success;
}

Status encode_secret_file_size(long int file_size, EncodeInfo *encInfo)
{
    // to read 32 bytes of RGB data from beautiful.bmp
    char str[32];
    fread(str, 32, sizeof(char), encInfo->fptr_src_image);
    // reusable function to encode the size
    encode_size_to_lsb(str, file_size);
    fwrite(str, 32, sizeof(char), encInfo->fptr_stego_image);
    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char ch;
    // bring the file pointer to start
    rewind(encInfo->fptr_secret);
    // fseek(encInfo -> fptr_secret, 0, SEEK_SET);
    for (int i = 0; i < encInfo->size_secret_file; i++)
    {
        // read 8 bytes of RGB from beautiful.bmp
        fread(encInfo->image_data, 8, sizeof(char), encInfo->fptr_src_image);
        // read 1 character from secret file
        fread(&ch, 1, sizeof(char), encInfo->fptr_secret);
        // call reusable function
        encode_byte_to_lsb(ch, encInfo->image_data);
        fwrite(encInfo->image_data, 8, sizeof(char), encInfo->fptr_stego_image);
    }
    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_stego)
{
    char ch;
    while (fread(&ch, 1, 1, fptr_src) > 0)
    {
        fwrite(&ch, 1, 1, fptr_stego);
    }
    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    // call rest of the encoding functions
    if (open_files(encInfo) == e_success)
    {
        printf("Opened files for Encoding successfully\n");
        printf("Started Encoding ...\n");
        if (check_capacity(encInfo) == e_success)
        {
            printf("Successfully Checked Capacity\n");
            if (copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
            {
                printf("Successfully Copied Header\n");
                if (encode_magic_string(MAGIC_STRING, encInfo) == e_success)
                {
                    printf("Successfully Encoded MAGIC STRING\n");
                    if (encode_size(strlen(".txt"), encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
                    {
                        printf("Successfully Encoded the Secret File Extension Size\n");
                        if (encode_secret_file_extn(encInfo->extn_secret_file, encInfo) == e_success)
                        {
                            printf("Successfully Encoded Secret File Extension\n");
                            if (encode_secret_file_size(encInfo->size_secret_file, encInfo) == e_success)
                            {
                                printf("Successfully Encoded Secret File Size\n");
                                if (encode_secret_file_data(encInfo) == e_success)
                                {
                                    printf("Successfully Encoded Secret Data \n");
                                    if (copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image) == e_success)
                                    {
                                        printf("Successfully Copied remaining Bytes\n");
                                    }
                                    else
                                    {
                                        printf("Failed to Copy the reamining data\n");
                                        return e_failure;
                                    }
                                }
                                else
                                {
                                    printf("Failed to Encode Secret File Data\n");
                                    return e_failure;
                                }
                            }
                            else
                            {
                                printf("Failed to Encode Secret File size\n");
                                return e_failure;
                            }
                        }
                        else
                        {
                            printf("Failed to Encode the Secret File Extension\n");
                            return e_failure;
                        }
                    }
                    else
                    {
                        printf("Failed to Encode Secret File Extension Size\n");
                        return e_failure;
                    }
                }
                else
                {
                    printf("Failed to Encode MAGIC STRING\n");
                    return e_failure;
                }
            }
            else
            {
                printf("Failed to Copy the Header Info\n");
                return e_failure;
            }
        }
        else
        {
            printf("Don't have enough Capacity to Encode the Data\n");
            return e_failure;
        }
    }
    else
    {
        printf("Failed to Open the files\n");
        return e_failure;
    }
    return e_success;
}
