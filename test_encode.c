#include <stdio.h>
#include<string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"

int main(int argc,char *argv[])
{
    if (argc == 1) {
        printf("ERROR: Please pass command line arguments\n");
        printf("Usage: \n");
        printf("For encoding: ./a.out -e <.bmp file> <.txt file> [stego_image.bmp]\n");
        printf("For decoding: ./a.out -d <.bmp file> [decoded_file.txt]\n");
        return 1;
    }

    OperationType op = check_operation_type(argv);

    if(op==e_encode)
    {   
        if (argc < 4 || argc > 5) {
            printf("ERROR: Invalid number of arguments for encoding\n");
            printf("Usage: ./a.out -e <.bmp file> <.txt file> [stego_image.bmp]\n");
            return 1;
        }
        EncodeInfo encInfo;
        Status ret = read_and_validate_encode_args(argv, &encInfo); 
        if(ret==e_success)
        {
            printf("INFO: Validation successfull\n");
        
            Status ret1 =do_encoding(&encInfo);
            if(ret1==e_success)
            {
                printf("INFO: Encoding successfull\n");
                return e_success;
            }
            else
            {
                printf("ERROR: Encoding failed\n");
                return e_failure;   
            }
        }
        else
        {
        printf("ERROR: Validation failed\n");
        return e_failure;
        }
        
    }
    else if(op==e_decode)
    {
        if (argc < 3 || argc > 4) {
            printf("ERROR: Invalid number of arguments for decoding\n");
            printf("Usage: ./a.out -d <.bmp file> [decoded_file.txt]\n");
            return 1;
        }
        DecodeInfo decInfo;
        Status ret = read_and_validate_decode_args(argv, &decInfo);
        if(ret == e_success)
        {
            printf("INFO: Validation successful\n");
            Status ret1 = do_decoding(&decInfo);
            if(ret1 == e_success)
            {
                printf("INFO: Decoding successful\n");
                return e_success;
            }
            else
            {
                printf("ERROR: Decoding failed\n");
                return e_failure;   
            }
        }
        else
        {
            printf("ERROR: Validation failed\n");
            return e_failure;
        }
    }
    else
    {
        printf("ERROR: Unsupported operation. Use -e for encode or -d for decode\n");
        return e_unsupported;
    }
}
OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1],"-e")==0)
    {
        printf("INFO: You have choosed encoding\n");
        return e_encode;
    }
    else if(strcmp(argv[1],"-d")==0)
    {
        printf("INFO: You have choosed decoding\n");
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}
Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    if(strstr(argv[2],".bmp")!= NULL)
    {
        printf("INFO: .bmp file is present\n");
        encInfo ->src_image_fname=argv[2];
    }
    else{
        printf("INFO: .bmp is not present\n");
        return e_failure;
    }
    if(strstr(argv[3],".txt")!= NULL)
    {
        printf("INFO: .txt file is present\n");
        encInfo->secret_fname=argv[3];
    }
    else{
        printf("INFO: .txt is not present\n");
        return e_failure;
    }
    if(strstr(argv[4],".bmp")!= NULL)
    {
        printf("INFO: stago.bmp file is present\n");
        encInfo ->stego_image_fname=argv[4];
    }
    else{
        strcpy(encInfo ->stego_image_fname,argv[4]);
    }

return e_success;
}

Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if(strstr(argv[2], ".bmp") != NULL)
    {
        printf("INFO: Stego BMP file is present\n");
        decInfo->stego_image_fname = argv[2];
    }
    else
    {
        printf("ERROR: Stego file is not BMP\n");
        return e_failure;
    }

    if(argv[3] != NULL)
    {
        printf("INFO: Output filename is set to %s\n", argv[3]);
        strcpy(decInfo->output_fname, argv[3]);
    }
    else
    {
        printf("INFO: Output filename is not provided. Defaulting to decoded.txt\n");
        strcpy(decInfo->output_fname, "decoded"); // Store base name
    }
    
    return e_success;
}
