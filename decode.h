#ifndef DECODE_H
#define DECODE_H

#include "types.h"
#include <stdio.h>
#define GREEN   "\033[0;32m"
#define RESET   "\033[0m"
/* Structure to store information for decoding process */
typedef struct _DecodeInfo
{
    char *stego_image_fname;   // Stego image file name
    FILE *fptr_stego_image;    // File pointer for stego image

    char *decode_fname;        // Output decoded file name
    FILE *fptr_output;         // File pointer for output file

    char image_data[8];        // Buffer to store 8 bytes of image data

} DecodeInfo;

/* Decoding function prototypes */

// Read and validate decode arguments
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo);

// Complete decoding process
Status do_decoding(DecodeInfo *decInfo);

// Open stego image and output files
Status open_decode_files(DecodeInfo *decInfo);

// Decode magic string to verify stego image
Status decode_magic_string(DecodeInfo *decInfo);

// Extract one byte from 8 LSBs
char decode_byte_from_lsb(char *image_data);

// Decode 32-bit size (extension size or file size)
Status decode_size_from_lsb(FILE *fptr_stego_image, int *size);

// Decode secret file extension
Status decode_secret_file_extn(int extn_size, DecodeInfo *decInfo, char *extn);

// Decode secret file data
Status decode_secret_file_data(DecodeInfo *decInfo, int size, FILE *fptr_output);

#endif