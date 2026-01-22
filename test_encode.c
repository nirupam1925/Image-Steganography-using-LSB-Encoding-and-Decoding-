/****************************************************************************************
 * Name        : BMP Image Steganography
 * Brief       : Program to encode and decode secret data into/from BMP image files
 * Author      : Niruapm Tiwari
 * Date        : 29/06/2025
 * Version     : 1.0
 * File        : main.c
 * 
 * Description :
 * This project allows hiding secret data inside BMP images using LSB technique.
 * It supports both encoding secret data and decoding hidden data from stego-images.
 * 
 ****************************************************************************************/


#include <stdio.h>
#include "encode.h"
#include "types.h"
#include <string.h>
#include "decode.h"

/*********************************************************************************************
 * @brief Main function that handles encoding or decoding based on command line arguments
 * 
 * @param argc Argument count
 * @param argv Argument vector
 * @return int Returns 0 on successful execution
 *********************************************************************************************/
int main(int argc, char* argv[])
{
    EncodeInfo encInfo;
    uint img_size;

    // Check operation type
    if (argv[1]!=NULL && check_operation_type(argv) == e_encode)
    {
    	printf("INFO ::: Encoding selected\n" );
        if(read_and_validate_encode_args(argv, &encInfo) == e_success)
        {
            printf("INFO ::: Read and validate Successful\n");
            if(do_encoding(&encInfo) == e_success)
            {
                printf(GREEN"INFO ::: Encoding Successfully Completed\n"RESET);
            }
            else
            {
                printf("INFO ::: Encoding not Completed\n");
            }
        }
        else
        {
            printf("INFO ::: Read and validate Not Successful\n");

        }
    }
    else if(check_operation_type(argv) == e_decode)
    {
        DecodeInfo decInfo;
        printf("INFO ::: Decoding selected\n");
        if(read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            printf("INFO ::: Read and validate Successful\n");
            if(do_decoding(&decInfo) == e_success)
            {
                printf(GREEN"INFO ::: Decoding Successfully Completed\n"RESET);
            }
            else
            {
                printf("INFO ::: Decoding not Completed\n");
            }
        }
        else
        {
            printf("INFO ::: Read and validate Not Successful\n");
        }
    }
    else
    {
        printf("INFO ::: Inavalid Input\n" );
    }

    return 0;
}

/*********************************************************************
 * @brief Checks the operation type from command line arguments
 * 
 * @param argv Argument vector
 * @return OperationType Returns e_encode, e_decode or e_unsupported
 *********************************************************************/
OperationType check_operation_type(char *argv[])
{
    if(strcmp(argv[1],"-e") == 0)
    {
        return e_encode;
    }
    else if(strcmp(argv[1],"-d") == 0)
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}

/**********************************************************************************
 * @brief Reads and validates encoding arguments from command line
 * 
 * @param argv Argument vector
 * @param encInfo Pointer to EncodeInfo structure
 * @return Status Returns e_success if arguments are valid, e_failure otherwise
 **********************************************************************************/
Status read_and_validate_encode_args(char* argv[], EncodeInfo* encInfo)
{
    //Check wheather it is .bmp or not argv[2]
    if(argv[2]!=NULL && strstr(argv[2], ".bmp")!=NULL)
    {
        encInfo -> src_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }
    //Check wheather it is .txt or not argv[3]
    if(argv[3]!=NULL && strstr(argv[3], ".txt")!=NULL)
    {
        encInfo -> secret_fname = argv[3];
    }
    else
    {
        return e_failure;
    }
    //Check last arg is it passing or not
    if(argv[4] == NULL)
    {
        encInfo -> stego_image_fname = "stego.bmp";
    }
    else
    {
        encInfo -> stego_image_fname = argv[4];
    }
    return e_success;
}

/***********************************************************************************
 * @brief Reads and validates decoding arguments from command line
 * 
 * @param argv Argument vector
 * @param decInfo Pointer to DecodeInfo structure
 * @return Status Returns e_success if arguments are valid, e_failure otherwise
 ***********************************************************************************/
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    //Check wheather it is .bmp or not argv[2]
    if(argv[2]!=NULL && strstr(argv[2], ".bmp")!=NULL)
    {
        decInfo -> stego_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }    
    //Check last arg is it passing or not
    if(argv[3] == NULL)
    {
        decInfo -> decode_fname = "decode";
    }
    else
    {       
        decInfo -> decode_fname = argv[3];
    }
    return e_success;
}