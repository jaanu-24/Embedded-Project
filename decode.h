#ifndef DECODE_H
#define DECODE_H

#include "types.h"

#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 4

typedef struct _DecodeInfo
{
    /* STEGO IMAGE INFO */
    char *stego_image_fname;
    FILE *fptr_stego_image;
    char image_data[MAX_IMAGE_BUF_SIZE];
    char *magic_string_data;

    /* SECRET FILE INFO */
    char *secret_fname;
    FILE *fptr_secret;
    char *dec_extn_secret_file;
    long size_secret_file;
    
} DecodeInfo;

/* Decoding function prototype */

/* Check operation type */
OperationType check_operation_type(char *argv[]);

/* Read and validate Decode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the Decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Get File pointers for i/p and o/p files */
Status open_files_decoding(DecodeInfo *decInfo);

/* Store Magic String */
Status decode_magic_string(DecodeInfo *decInfo);

/* Decode data from image */
Status decode_data_from_image(int size, FILE *fptr_stego_image, DecodeInfo *decInfo);

/* Decode byte from lsb */
Status decode_byte_from_lsb(char *data, char *image_buffer);

/* Decode file extn size */
Status decode_file_extn_size(int size, FILE *fptr_stego_image);

/* Decode size from lsb */
Status decode_size_from_lsb(char *buffer, int *size);

/* Decode secret file extn */
Status decode_secret_file_extn(char *file_extn, DecodeInfo *decInfo);

/* Decode extension data from image */
Status decode_extn_data_from_image(int size, FILE *fptr_stego_image, DecodeInfo *decInfo);

/* Decode secret file size */
Status decode_secret_file_size(int file_size, DecodeInfo *decInfo);

/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo);

#endif