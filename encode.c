#include<stdio.h>
#include "encode.h"
#include "types.h"
#include"common.h"
#include<string.h>
#include<stdlib.h>

/* Function Definitions */
Status do_encoding(EncodeInfo *encInfo)
{
    printf("INFO: Encoding started.\n");
    if (open_files(encInfo) == e_failure)
    {
        printf("ERROR: Opening files failed\n");
        return e_failure;
    }

    // 1. Get secret file size
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);
    printf("INFO: Secret file size = %lu bytes\n", encInfo->size_secret_file);

    // 2. Check capacity
    if (check_capacity(encInfo) == e_failure)
    {
        printf("ERROR: Check capacity failed\n");
        return e_failure;
    }

    // 3. Read magic string
    printf("Enter the magic string: ");
    scanf("%[^\n]", encInfo->magic_string);

    // 4. Copy BMP header (54 bytes)
    copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image);//encoded bytes =54

    // 5. Encode magic string length
    int magic_len = strlen(encInfo->magic_string);
    encode_magic_string_len(magic_len, encInfo);//encoded bytes =32 ,total =86

    // 6. Encode magic string
    encode_magic_string(encInfo->magic_string, encInfo);//encoded bytes =16, total =102

    // 7. Get secret file extension length
    int extn_len = get_secret_file_extn_len(encInfo);

    // 8. Encode secret file extension length
    encode_secret_file_extn_len(extn_len, encInfo);//encodded bytes =32, total 134

    // 9. Encode secret file extension
    encode_secret_file_extn(encInfo->extn_secret_file, encInfo);//encodded bytes =32,total 166

    // 10. Reset secret file pointer before encoding size/data (Step 11)
    rewind(encInfo->fptr_secret);

    // 11. Encode secret file size
    encode_secret_file_size(encInfo->size_secret_file, encInfo);//encodded bytes =32,total 198

    // 12. Encode secret file data
    encode_secret_file_data(encInfo);//encoded bytes =200,total 398

    // 13. Copy remaining image data
    copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image);

    // 14. Verify final size of source vs stego image
    fseek(encInfo->fptr_src_image, 0, SEEK_END);
    long src_size = ftell(encInfo->fptr_src_image);

    fseek(encInfo->fptr_stego_image, 0, SEEK_END);
    long stego_size = ftell(encInfo->fptr_stego_image);

    printf("INFO: Source image size = %ld bytes\n", src_size);
    printf("INFO: Stego  image size = %ld bytes\n", stego_size);

    if (src_size == stego_size)
        printf("SUCCESS: Stego image size matches source image size ✅\n");
    else
        printf("WARNING: Size mismatch (%ld vs %ld)\n", src_size, stego_size);


    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);
    return e_success;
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
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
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

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    //fseek(fptr_image, 0, SEEK_SET);
    rewind(fptr_image);

    // Return image capacity
    return width * height * 3;
}


Status check_capacity(EncodeInfo *encInfo)
{
    int magic_str_size = sizeof(int);//4bytes
    int magic_str_len = strlen(encInfo->magic_string);//(no. of bytes = strlen("#*") = 2)
    int secret_extn_size= sizeof(int);//4 bytes
    int extn_len = strlen(encInfo->extn_secret_file);
    int secret_size_bytes = sizeof(int);//4  bytes
    long secret_size = encInfo->size_secret_file;//(no. of bytes = file size)
    int bmp_header_size = 54;

    long no_of_bytes_to_encode= (magic_str_size + magic_str_len + secret_extn_size + 
                                extn_len +secret_size_bytes + secret_size +bmp_header_size)*8;


    long src_file_size = get_image_size_for_bmp(encInfo->fptr_src_image);
    if(src_file_size-54 >=no_of_bytes_to_encode)
    {
        printf("INFO: Image has enough capacity to encode\n");
        return e_success;
    }
     else
    {
        printf("ERROR: Image does not have enough capacity\n");
        return e_failure;
    }
}

uint get_file_size(FILE *fptr)
{
    fseek(fptr, 0, SEEK_END);     
    uint size = ftell(fptr);      
    rewind(fptr);                 
    return size;
}


Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    char buffer[54];
    if(fread(buffer, 1, 54, fptr_src_image) != 54)
    {
        printf("ERROR: Failed to read BMP header\n");
        return e_failure;
    }
    fwrite(buffer, 1, 54, fptr_dest_image);
    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    int n =7;                   
    
    for(int i = 0; i <8;i++)
    {
        char mask =1<<n;//to fetch  nth bit
        char bit =data & mask;
        image_buffer[i]=image_buffer[i] & 0xFE;//to clear lsb of ith index
        bit =bit >>n;
        image_buffer[i]=image_buffer[i] | bit;
        n--;
    }
    return e_success;
}
Status encode_size_to_lsb(int data, char *image_buffer)
{
    int n =31;
    for (int i = 0; i < 32; i++)
    {
        int mask =1 <<n;
        int bit =data & mask;
        image_buffer[i]=image_buffer[i] & 0xFE;
        bit = bit >> n;
        image_buffer[i]=image_buffer[i] | (char)bit;
        n--;
    }
    return e_success;
}
Status encode_magic_string_len(int len, EncodeInfo *encInfo)
{
    
    char buffer[32];
    if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
    {
        printf("ERROR: fread failed while encoding magic length\n");
        return e_failure;
    }
    encode_size_to_lsb(len,buffer);
    fwrite(buffer, 1, 32, encInfo->fptr_stego_image);
    printf("INFO: magic string length is encodded.\n");
    return e_success;
    
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    int i;
    int magic_len = strlen(magic_string);
    for (i = 0; i < magic_len; i++)
    {
        char buffer[8];
        if (fread(buffer, 1, 8, encInfo->fptr_src_image) != 8)
        {
            printf("ERROR: fread failed while encoding magic string\n");
            return e_failure;
        }
        encode_byte_to_lsb(magic_string[i],buffer);
        fwrite(buffer, 1, 8, encInfo->fptr_stego_image);
    }
    printf("INFO: magic string is encodded.\n");
    return e_success;

}

int get_secret_file_extn_len(EncodeInfo *encInfo)
{
    char *ret = strstr(encInfo->secret_fname, ".");

    if (ret == NULL)
    {
        printf("ERROR: Secret file has no extension\n");
        return 0;
    }

    strcpy(encInfo->extn_secret_file, ret);

    int len = strlen(ret);

    return len;
}


Status encode_secret_file_extn_len(int len,EncodeInfo *encInfo)
{
    char buffer[32];
    if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
    {
        printf("ERROR: fread failed while encoding extn length\n");
        return e_failure;
    }
    encode_size_to_lsb(len,buffer);
    fwrite(buffer, 1, 32, encInfo->fptr_stego_image);
    printf("INFO: Secret file extn length is encodded.\n");
    return e_success;
}
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    int i, len = strlen(file_extn);

    for (i = 0; i < len; i++)
    {
        char buffer[8];
        if (fread(buffer, 1, 8, encInfo->fptr_src_image) != 8)
        {
            printf("ERROR: fread failed while encoding file extn\n");
            return e_failure;
        }
        encode_byte_to_lsb(file_extn[i], buffer);
        fwrite(buffer, 1, 8, encInfo->fptr_stego_image);
    } 
    printf("INFO: Secret file extension is encodded.\n");
    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];
    if (fread(buffer, 1, 32, encInfo->fptr_src_image) != 32)
    {
        printf("ERROR: fread failed while encoding file size\n");
        return e_failure;
    }
    encode_size_to_lsb(file_size, buffer);
    fwrite(buffer, 1, 32, encInfo->fptr_stego_image);
    printf("INFO: Secret file size is encodded.\n");
    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char ch;
    while (fread(&ch, 1, 1, encInfo->fptr_secret) == 1)
    {
        char buffer[8];

        if (fread(buffer, 1, 8, encInfo->fptr_src_image) != 8)
        {
            printf("ERROR: fread failed while encoding secret data\n");
            return e_failure;
        }
        encode_byte_to_lsb(ch, buffer);
        fwrite(buffer, 1, 8, encInfo->fptr_stego_image);
    }
    printf("INFO: Secret file data is encoded.\n");
    return e_success;
}


Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;
    while (fread(&ch, 1, 1, fptr_src) == 1)
    {
        fwrite(&ch, 1, 1, fptr_dest);
    }
    printf("INFO: Remaining data copied successfully.\n");
    return e_success;
}
