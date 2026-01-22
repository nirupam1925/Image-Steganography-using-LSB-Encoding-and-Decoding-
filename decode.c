#include <stdio.h>
#include <string.h>
#include "decode.h"
#include "common.h"

/**********************************************************
 * @brief Extracts a byte from the 8 LSBs of image data
 * 
 * @param image_data Pointer to 8 bytes of image data
 * @return char Extracted byte from LSBs
 **********************************************************/
char decode_byte_from_lsb(char *image_data)
{
    char data = 0;
    for (int i = 0; i < 8; i++)
    {
        data = (data << 1) | (image_data[i] & 1);
    }
    return data;
}

/**************************************************************************
 * @brief Decodes the magic string
 * 
 * @param decInfo Pointer to DecodeInfo structure
 * @return Status e_success if magic string matches, e_failure otherwise
 ***************************************************************************/
Status decode_magic_string(DecodeInfo *decInfo)
{
    // Take a buffer for magic string
    char buffer[strlen(MAGIC_STRING) + 1];

    for (int i = 0; i < strlen(MAGIC_STRING); i++)
    {
        fread(decInfo->image_data, 8, sizeof(char), decInfo->fptr_stego_image);
        buffer[i] = decode_byte_from_lsb(decInfo->image_data);
    }
    // Added null at end of the string
    buffer[strlen(MAGIC_STRING)] = '\0';
    // Check magic string
    if (strcmp(buffer, MAGIC_STRING) == 0)
    {
        printf(GREEN"INFO ::: Magic string %s decoded successfully\n"RESET,buffer);
        return e_success;
    }
    else
    {
        printf("ERROR ::: Magic string not found. Probably not a stego image.\n");
        return e_failure;
    }
}

/************************************************************************
 * @brief Decodes size (32 bits) hidden using LSB of 32 image bytes
 * 
 * @param fptr_stego_image Pointer to stego image file
 * @param size Pointer to store decoded size
 * @return Status Always returns e_success
 ************************************************************************/
Status decode_size_from_lsb(FILE *fptr_stego_image, int *size)
{
    char ch;
    *size = 0;

    for (int i = 0; i < 32; i++)
    {
        fread(&ch, 1, sizeof(char), fptr_stego_image); // Read one byte at a time
        *size = (*size << 1) | (ch & 1);  // Extract LSB bit
    }
    return e_success;
}

/***************************************************************
 * @brief Decodes secret file extension from stego image
 * 
 * @param extn_size Size of the extension to decode
 * @param decInfo Pointer to DecodeInfo structure
 * @param extn Buffer to store decoded extension
 * @return Status Always returns e_success
 **************************************************************/
Status decode_secret_file_extn(int extn_size, DecodeInfo *decInfo, char *extn)
{
    for (int i = 0; i < extn_size; i++)
    {
        fread(decInfo->image_data, 8, sizeof(char), decInfo->fptr_stego_image);
        extn[i] = decode_byte_from_lsb(decInfo->image_data);
    }
    extn[extn_size] = '\0';
    printf("INFO ::: Secret file extension decoded: %s\n", extn);

    return e_success;
}

/*********************************************************
 * @brief Decodes secret file data from stego image
 * 
 * @param decInfo Pointer to DecodeInfo structure
 * @param size Size of secret data to decode
 * @param fptr_output Pointer to output file
 * @return Status Always returns e_success
 *********************************************************/
Status decode_secret_file_data(DecodeInfo *decInfo, int size, FILE *fptr_output)
{
    char ch;
    printf("INFO ::: Secret message: ");
    
    for (int i = 0; i < size; i++)
    {
        fread(decInfo->image_data, 8, sizeof(char), decInfo->fptr_stego_image);
        ch = decode_byte_from_lsb(decInfo->image_data);
        
        fwrite(&ch, 1, sizeof(char), fptr_output); // Save to file
        printf(GREEN"%c"RESET, ch);  // Print to console
    }
    printf("\nINFO ::: Secret file data decoded successfully\n");
    return e_success;
}

/*********************************************************************************
 * @brief Opens stego image and output file for decoding
 * 
 * @param decInfo Pointer to DecodeInfo structure
 * @return Status e_success if both files open successfully, e_failure otherwise
 **********************************************************************************/
Status open_decode_files(DecodeInfo *decInfo)
{
    // Open stego.bmp file in "rb" mode
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    // Validete file open or not
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        printf("ERROR ::: Unable to open stego image file %s\n", decInfo->stego_image_fname);
        return e_failure;
    }
    // Open output file in "w" mode
    decInfo->fptr_output = fopen(decInfo->decode_fname, "w");
    // Validate file is opened or not
    if (decInfo->fptr_output == NULL)
    {
        perror("fopen");
        printf("ERROR ::: Unable to open output file %s\n", decInfo->decode_fname);
        return e_failure;
    }
    return e_success;
}

/**
 * @brief Performs complete decoding process
 * 
 * @param decInfo Pointer to DecodeInfo structure
 * @return Status e_success if decoding succeeds, e_failure otherwise
 */
Status do_decoding(DecodeInfo *decInfo)
{
    int extn_size = 0, secret_size = 0;
    char extn[10]; // Supports extensions like '.txt'
    // Open files to decode
    if (open_decode_files(decInfo) == e_success)
    {
        printf("INFO ::: Files open successfully\n");
        // Skip BMP header (54 bytes)
        fseek(decInfo->fptr_stego_image, 54, SEEK_SET);
        // Decode magic string
        if (decode_magic_string(decInfo) != e_success)
            return e_failure;
        // Decode extension size
        if (decode_size_from_lsb(decInfo->fptr_stego_image, &extn_size)!= e_success)
            return e_failure;

        printf("INFO ::: Extension size decoded successfully: %d\n", extn_size);
        // Decode secret file extension
        if (decode_secret_file_extn(extn_size, decInfo, extn) != e_success)
            return e_failure;

        printf("INFO ::: Extension decoded successfully: %s\n", extn);
        // Decode extension size
        if (decode_size_from_lsb(decInfo->fptr_stego_image, &secret_size) != e_success)
            return e_failure;

        printf("INFO ::: Secret file size decoded successfully: %d\n", secret_size);
        // Decode secret file data 
        if (decode_secret_file_data(decInfo, secret_size, decInfo->fptr_output) != e_success)
            return e_failure;
        return e_success;
    }
    printf("ERROR ::: Failed to open files\n");
    return e_failure;
}