#ifndef DECODE_H
#define DECODE_H

#include "types.h"

typedef struct _DecodeInfo
{
    // Input stego image file
    char *stego_image_fname;
    FILE *fptr_stego_image;

    // Output secret file
    char output_fname[100];
    FILE *fptr_secret;

    // Secret file size (decoded from image)
    long size_secret_file;

    //magic string
    char verify_magic[20];

} DecodeInfo;

/* Function Prototypes */
/* Read and validate Decode args from argv */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

/* Perform the decoding */
Status do_decoding(DecodeInfo *decInfo);

/* Get File pointers for i/p and o/p files */
Status dopen_files(DecodeInfo *decInfo);

/* Decode a byte from LSB of image data array */
Status decode_byte_from_lsb(char *data, char *image_buffer);

/* Decode a size from LSB of image data array */
Status decode_size_from_lsb(int *data, DecodeInfo *decInfo);
//Status decode_size_from_lsb(int *data, char *image_buffer);

/* Decode magic string from image */
Status decode_magic_string(char *magic_string, int len, DecodeInfo *decInfo);

/* Decode secret file extension */
Status decode_secret_file_extn(char *file_extn, int len, DecodeInfo *decInfo);

/* Decode secret file size */
Status decode_secret_file_size(long *file_size, DecodeInfo *decInfo);

/* Decode secret file data */
Status decode_secret_file_data(DecodeInfo *decInfo, long file_size);

#endif

