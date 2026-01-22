#include <stdio.h>
#include "encode.h"
#include "types.h"
#include "common.h"
#include<string.h>
/* Function Definitions */

/********************************************************************
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 ********************************************************************/
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);

    // Return image capacity
    return width * height * 3;
}

/********************************************************** 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 **********************************************************/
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
/****************************************************
 * @brief Gets the size of a file
 * 
 * @param secret File pointer to the secret file
 * @return uint Size of the file in bytes
 ***************************************************/
uint get_file_size(FILE* secret)
{
    // Reach at file end
    fseek(secret,0,SEEK_END);
    return ftell(secret);
}

/*************************************************************************************
 * @brief Checks if the image has enough capacity to hold the secret data
 * 
 * @param encInfo Pointer to EncodeInfo structure
 * @return Status Returns e_success if capacity is sufficient, e_failure otherwise
 *************************************************************************************/
Status check_capacity(EncodeInfo* encInfo)
{
    //get .bmp file size
    encInfo -> image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    //get secret file size
    encInfo -> size_secret_file = get_file_size(encInfo->fptr_secret);
    if(encInfo->image_capacity >(54+16+32+32+(encInfo->size_secret_file *8)))
    {
        return e_success;
    }
    else
    {
        return e_failure;
    }
}

/**************************************************************
 * @brief Copies BMP header from source image to stego image
 * 
 * @param src File pointer to source image
 * @param stego File pointer to stego image
 * @return Status Always returns e_success
 **************************************************************/
Status copy_bmp_header(FILE* src, FILE* stego)
{
    //54 bytes is copying to stego
    char str[54];
    //offset will reset to zero from 18
    rewind(src);
    //read from src file
    fread(str,54,sizeof(char),src);
    fwrite(str,54,sizeof(char),stego);
    return e_success;
}

/**********************************************************************
 * @brief Encodes a byte of data into LSB of image data
 * 
 * @param data Byte to encode
 * @param image_data Pointer to 8 bytes of image data
 * @return Status Always returns e_success
 *********************************************************************/
Status encode_byte_to_lsb(char data, char* image_data)
{
    for(int i=0;i<8;i++)
    {
        image_data[i] = (image_data[i] & 0xFE) | ((data & (1<<(7-i)))>>(7-i));
    }
    return e_success;
}

/****************************************************************
 * @brief Encodes data into image using LSB steganography
 * 
 * @param data Pointer to data to encode
 * @param size Size of data to encode
 * @param fptr_src_image File pointer to source image
 * @param fptr_stego_image File pointer to stego image
 * @param encInfo Pointer to EncodeInfo structure
 * @return Status Always returns e_success
 ****************************************************************/
Status encode_data_to_image(const char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image,EncodeInfo* encInfo)
{
    for(int i=0;i<size;i++)
    {
        fread(encInfo->image_data,8,sizeof(char),encInfo->fptr_src_image);
        encode_byte_to_lsb(data[i],encInfo->image_data);
        fwrite(encInfo->image_data,8,sizeof(char),encInfo->fptr_stego_image);
    }
    return e_success;
}

/****************************************************
 * @brief Encodes magic string into the image
 * 
 * @param magic_str Magic string to encode
 * @param encInfo Pointer to EncodeInfo structure
 * @return Status Always returns e_success
 ****************************************************/
Status encode_magic_string(const char* magic_str, EncodeInfo* encInfo)
{
    encode_data_to_image(magic_str,strlen(magic_str),encInfo->fptr_src_image,encInfo->fptr_stego_image, encInfo);
    return e_success;
}

/****************************************************
 * @brief Encodes size into LSB of 32 bytes
 * 
 * @param str Pointer to 32 bytes of image data
 * @param size Size value to encode
 * @return Status Always returns e_success
 ***************************************************/
Status encode_size_to_lsb(char *str, int size)
{
    for (int i = 0; i < 32; i++)
    {
        int bit = (size >> (31 - i)) & 1;
        str[i] = (str[i] & 0xFE) | bit;
    }
    return e_success;
}

/******************************************************
 * @brief Encodes size value into image
 * 
 * @param size Size value to encode
 * @param src_fptr File pointer to source image
 * @param Stego_fptr File pointer to stego image
 * @return Status Always returns e_success
 *****************************************************/
Status encode_size(int size,FILE* src_fptr, FILE* Stego_fptr)
{
    char str[32];
    fread(str,32,sizeof(char),src_fptr);
    encode_size_to_lsb(str, size);
    fwrite(str,32,sizeof(char),Stego_fptr);
    return e_success;
}

/*************************************************************
 * @brief Encodes secret file extension into image
 * 
 * @param file_extn File extension to encode
 * @param encInfo Pointer to EncodeInfo structure
 * @return Status Always returns e_success
 **************************************************************/
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    file_extn = ".txt";
    encode_data_to_image(file_extn,strlen(file_extn),encInfo->fptr_src_image,encInfo->fptr_stego_image,encInfo);
    return e_success;
}

/*****************************************************
 * @brief Encodes secret file size into image
 * 
 * @param file_size Size of secret file
 * @param encInfo Pointer to EncodeInfo structure
 * @return Status Always returns e_success
 *****************************************************/
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char str[32];
    fread(str,32,sizeof(char),encInfo->fptr_src_image);
    encode_size_to_lsb(str,file_size);
    fwrite(str,32,sizeof(char),encInfo->fptr_stego_image);
    return e_success;
}

/**************************************************
 * @brief Encodes secret file data into image
 * 
 * @param encInfo Pointer to EncodeInfo structure
 * @return Status Always returns e_success
 **************************************************/
Status encode_secret_file_data(EncodeInfo* encInfo)
{
    char ch;
    fseek(encInfo->fptr_secret,0,SEEK_SET);
    for(int i=0;i<encInfo->size_secret_file;i++)
    {
        fread(encInfo->image_data,8,sizeof(char),encInfo->fptr_src_image);
        fread(&ch,1,sizeof(char),encInfo->fptr_secret);
        encode_byte_to_lsb(ch,encInfo->image_data);
        fwrite(encInfo->image_data,8,sizeof(char),encInfo->fptr_stego_image);
    }
    return e_success;
}

/*********************************************************************
 * @brief Copies remaining image data from source to stego image
 * 
 * @param fptr_src File pointer to source image
 * @param fptr_stego File pointer to stego image
 * @return Status Always returns e_success
 *********************************************************************/
Status copy_remaining_img_data(FILE* fptr_src, FILE* fptr_stego)
{
    char ch;
    while(fread(&ch,1,sizeof(char),fptr_src) > 0)
    {
        fwrite(&ch,1,sizeof(char),fptr_stego);
    }
    return e_success;
}

/******************************************************************************
 * @brief Performs complete encoding process
 * 
 * @param encInfo Pointer to EncodeInfo structure
 * @return Status Returns e_success if encoding succeeds, e_failure otherwise
 *******************************************************************************/
Status do_encoding(EncodeInfo* encInfo)
{
    //open files
    if(open_files(encInfo) == e_success)
    {
        printf("INFO ::: Files opened successfully \n");
        //check file capacity to encode
        if(check_capacity(encInfo) == e_success)
        {
            printf("INFO ::: Image has enough capacity\n");
            //Copy .bmp header to stego
            if(copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_success)
            {
                printf("INFO ::: 54 Bytes copied successfully\n");
                //Encode magic string to stego
                if(encode_magic_string(MAGIC_STRING, encInfo)== e_success)
                {
                    printf("INFO ::: Encode magic string successfully completed\n");
                    if(encode_size(strlen(".txt"),encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_success)
                    {
                        printf("INFO ::: Extension size successfully completed\n");
                        //Encode secret file extension
                        if(encode_secret_file_extn(encInfo->extn_secret_file,encInfo) == e_success)
                        {
                            printf("INFO ::: Extension .txt successfully completed\n");
                            //Encode .txt file size to .bmp
                            if(encode_secret_file_size(encInfo->size_secret_file,encInfo) == e_success)
                            {
                                printf("INFO ::: Extension .txt file size successfully completed\n");
                                //Encode secret data to .bmp file
                                if(encode_secret_file_data(encInfo) == e_success)
                                {
                                   printf("INFO ::: secret data successfully completed\n"); 
                                   //Encoded leftover data to stego image
                                   if(copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_success)
                                   {
                                        printf("INFO ::: Leftover data successfully completed\n");
                                        return e_success; // Only return success here when everything completes
                                   }
                                   else
                                   {
                                        printf("INFO ::: Leftover data not copied");
                                        return e_failure;
                                   }
                                }
                                else
                                {
                                    printf("INFO ::: Secret data not completed\n");
                                    return e_failure;
                                }
                            }
                            else
                            {
                                printf("INFO ::: Extension .txt file size not completed\n");
                                return e_failure;
                            }
                        }
                        else
                        {
                            printf("INFO :: Extension .txt not completed\n");
                            return e_failure;
                        }
                    }
                    else
                    {
                        printf("INFO ::: Extension size not completed\n");
                        return e_failure;
                    }
                }
                else
                {
                    printf("INFO ::: Encode magic string not completed\n");
                    return e_failure;
                }
            }
            else
            {
                printf("INFO ::: Header not copied successfully\n");
                return e_failure;
            }
        }
        else
        {
            printf("INFO ::: Image does not have enough capacity\n");
            return e_failure;
        }
    }
    else
    {
        printf("INFO ::: Files opened unsuccessful\n");
        return e_failure;  // Added this return statement
    }
}