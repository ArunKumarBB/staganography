#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "decode.h"
#include "types.h"
#include "common.h"

//open files
Status dopen_files(DecodeInfo *decInfo) {
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    if (decInfo->fptr_stego_image == NULL) {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }
    return e_success;
}

Status do_decoding(DecodeInfo *decInfo) {
    printf("INFO: Decoding started.\n");

    if (dopen_files(decInfo) == e_failure) {
        printf("ERROR: Opening files failed\n");
        return e_failure;
    }

    fseek(decInfo->fptr_stego_image, 54, SEEK_SET);

    // Decode magic string length
    int magic_len;
    decode_size_from_lsb(&magic_len, decInfo);
    printf("INFO: Decoded magic string length: %d\n", magic_len);

    printf("Enter magic string for verification:");
    scanf("%[^\n]",decInfo->verify_magic);

    char magic_string[magic_len + 1];
    decode_magic_string(magic_string, magic_len, decInfo);
    magic_string[magic_len] = '\0'; // Null-terminate the string
    printf("INFO: Decoded magic string: %s\n", magic_string);

    
    

    if (strcmp(magic_string, decInfo->verify_magic) != 0) {
        printf("ERROR: Not a stego file, magic string mismatch\n");
        return e_failure;
    }

    // Decode secret file extension length
    int extn_len;
    decode_size_from_lsb(&extn_len, decInfo);
    printf("INFO: Decoded secret file extension length: %d\n", extn_len);

    // Decode secret file extension
    char extn_secret_file[extn_len + 1];
    decode_secret_file_extn(extn_secret_file, extn_len, decInfo);
    extn_secret_file[extn_len] = '\0';
    printf("INFO: Decoded secret file extension: %s\n", extn_secret_file);


    // Check if the output file name already contains the extension
    if (strstr(decInfo->output_fname, extn_secret_file) == NULL) 
    {
        strcat(decInfo->output_fname, extn_secret_file);
    }

    printf("INFO: Output file will be %s\n", decInfo->output_fname);

    // Open output file with the decoded extension
    decInfo->fptr_secret = fopen(decInfo->output_fname, "wb");
    if (decInfo->fptr_secret == NULL) {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to create output file %s\n", decInfo->output_fname);
        return e_failure;
    }

    // Decode secret file size
    long file_size;
    decode_secret_file_size(&file_size, decInfo);
    printf("INFO: Decoded secret file size: %ld bytes\n", file_size);

    // Decode secret file data
    decode_secret_file_data(decInfo, file_size);
    printf("INFO: Secret data extracted to %s\n", decInfo->output_fname);

    fclose(decInfo->fptr_stego_image);
    fclose(decInfo->fptr_secret);

    return e_success;
}


// Decode a byte from LSB of image data array 
Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    unsigned char value = 0;
    int n = 7;

    for (int i = 0; i < 8; i++)
    {
        int bit = image_buffer[i] & 1;   // fetch LSB
        bit =bit <<n;
        value = value | bit;             // place at correct position
        n--;
    }

    *data = value;
    return e_success;
}


// Decode a size from LSB of image data array 
Status decode_size_from_lsb(int *data, DecodeInfo *decInfo)
{
    char image_buffer[32];   
    fread(image_buffer, 1, 32, decInfo->fptr_stego_image);

    unsigned int value = 0;
    int n = 31;

    for (int i = 0; i < 32; i++)
    {
        int bit = image_buffer[i] & 1;
        bit =bit <<n;   
        value = value | bit;            
        n--;
    }

    *data = value;
    return e_success;
}

// Function to decode magic string from image 
Status decode_magic_string(char *magic_string, int len, DecodeInfo *decInfo) {
    char image_buffer[8];
    for (int i = 0; i < len; i++) {
        fread(image_buffer, 1, 8, decInfo->fptr_stego_image);
        decode_byte_from_lsb(&magic_string[i], image_buffer);
    }
    return e_success;
}

// decode secret file extension
Status decode_secret_file_extn(char *file_extn, int len, DecodeInfo *decInfo) {
    char image_buffer[8];
    for (int i = 0; i < len; i++) {
        fread(image_buffer, 1, 8, decInfo->fptr_stego_image);
        decode_byte_from_lsb(&file_extn[i], image_buffer);
    }
    return e_success;
}

//decode secret file size 
Status decode_secret_file_size(long *file_size, DecodeInfo *decInfo) {
    char image_buffer[32];
    fread(image_buffer, 1, 32, decInfo->fptr_stego_image);
    *file_size = 0;
    for (int i = 0; i < 32; i++) {
        long lsb = image_buffer[i] & 0x01;
        *file_size = (*file_size << 1) | lsb;
    }
    return e_success;
}

// decode secret file data 
Status decode_secret_file_data(DecodeInfo *decInfo, long file_size) {
    char image_buffer[8];
    char decoded_byte;
    for (long i = 0; i < file_size; i++) {
        fread(image_buffer, 1, 8, decInfo->fptr_stego_image);
        decode_byte_from_lsb(&decoded_byte, image_buffer);
        fwrite(&decoded_byte, 1, 1, decInfo->fptr_secret);
    }
    return e_success;
}
