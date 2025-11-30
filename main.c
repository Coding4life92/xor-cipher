#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stddef.h>
#include <limits.h>

// -- Constants --

#define BUFFER_SIZE 4096

// --- Custom Exit Codes ---
#define EXIT_USAGE_ERROR 2
#define EXIT_INPUT_FILE_ERROR 3
#define EXIT_OUTPUT_FILE_ERROR 4
#define EXIT_FILE_INFO_ERROR 5

// --- Function Prototypes ---
void print_usage(const char *prog_name);

int main(int argc, char *argv[])
{
    int exit_status = EXIT_SUCCESS;

    // --- Help Flag Check ---
    if (argc == 2 && (strcmp(argv[1], "-h") == 0 || strcmp(argv[1], "--help") == 0))
    {
        printf("Simple XOR File Encrypter/Decrypter\n\n");
        printf("Usage: %s <mode> <key> <input_file> <output_file>\n", argv[0]);
        printf("   or: %s -h | --help\n\n", argv[0]);

        printf("Arguments:\n");
        printf("  <mode>        : Operation mode. Must be one of:\n");
        printf("                  -e : Encrypt the input file.\n");
        printf("                  -d : Decrypt the input file.\n");
        printf("  <key>         : The secret key (string) to use for XOR operation.\n");
        printf("                  Must not be empty. If shorter than the file,\n");
        printf("                  the key will be reused cyclically.\n");
        printf("  <input_file>  : Path to the file to be processed.\n");
        printf("  <output_file> : Path where the resulting file will be saved.\n\n");

        printf("Options:\n");
        printf("  -h, --help    : Display this help message and exit.\n\n");

        printf("Example:\n");
        printf("  %s -e MySecretKey document.txt document.enc\n", argv[0]);
        printf("  %s -d MySecretKey document.enc document.dec\n", argv[0]);

        exit(EXIT_SUCCESS);
    }

    // --- Argument Count Validation ---
    if (argc != 5)
    {
        fprintf(stderr, "Error: Incorrect number of arguments.\n");
        fprintf(stderr, "Usage: %s <mode> <key> <input_file> <output_file>\n", argv[0]);
        fprintf(stderr, "  <mode>: -e (encrypt) or -d (decrypt)\n");
        fprintf(stderr, "Run '%s --help' for more detailed instructions.\n", argv[0]);

        return EXIT_USAGE_ERROR;
    }

    // --- Argument Processing & Validation ---
    char *mode_arg = argv[1];
    char *key_arg = argv[2];
    char *input_filename = argv[3];
    char *output_filename = argv[4];

    // Validate Mode (kept for user error checking even though XOR is identical)
    if (strcmp(mode_arg, "-e") != 0 && strcmp(mode_arg, "-d") != 0)
    {
        fprintf(stderr, "Error: Invalid mode '%s'. Use -e for encrypt or -d for decrypt.\n\n", mode_arg);
        print_usage(argv[0]);
        return EXIT_USAGE_ERROR;
    }

    // Validate Key
    size_t key_length = strlen(key_arg);
    if (key_length == 0)
    {
        fprintf(stderr, "Error: Key cannot be empty.\n\n");
        print_usage(argv[0]);
        return EXIT_USAGE_ERROR;
    }

    // --- File Handling ---
    FILE *inputFile = NULL;
    FILE *outputFile = NULL;
    char buffer[BUFFER_SIZE];
    long file_size = -1;

    // Open Input File
    inputFile = fopen(input_filename, "rb");
    if (inputFile == NULL)
    {
        fprintf(stderr, "Error opening input file '%s': ", input_filename);
        perror(NULL);
        return EXIT_INPUT_FILE_ERROR;
    }

    // --- Get Input File Size ---
    printf("Debug: Determing input file size...\n");

    if (fseek(inputFile, 0, SEEK_END) != 0)
    {
        fprintf(stderr, "Error: Failed to seek to end of input file '%s': ", input_filename);
        perror(NULL);
        fclose(inputFile);
        return EXIT_FILE_INFO_ERROR;
    }

    file_size = ftell(inputFile);
    if (file_size == -1L)
    {
        fprintf(stderr, "Error: Failed to determine size of input file '%s': ", input_filename);
        perror(NULL);
        fclose(inputFile);
        return EXIT_FILE_INFO_ERROR;
    }

    if (fseek(inputFile, 0, SEEK_SET) != 0)
    {
        fprintf(stderr, "Error: Failed to seek back to beginning of input file '%s': ", input_filename);
        perror(NULL);
        fclose(inputFile);
        return EXIT_FILE_INFO_ERROR;
    }

    if (file_size == 0)
    {
        printf("Warning: Input file '%s' is empty. Output file will also be empty.\\n", input_filename);
    }
    else
    {
        printf("Debug: Input file size: %ld bytes\n", file_size);
    }

    // Open Output File
    outputFile = fopen(output_filename, "wb");
    if (outputFile == NULL)
    {
        fprintf(stderr, "Error: Could not open output file '%s'\n", output_filename);
        perror(NULL);

        fclose(inputFile);
        fprintf(stderr, "Closed input file '%s' due to output file error.\n", input_filename);

        return EXIT_OUTPUT_FILE_ERROR;
    }

    // --- Block-Based Processing Setup ---
    size_t bytes_read = 0;
    unsigned long key_index = 0;
    unsigned long long total_bytes_processed = 0;

    int last_reported_percentage = -1;

    printf("\nDebug: Starting main processing logic (byte-by-byte XOR)...\n");

    // --- Core Processing Loop ---
    while ((bytes_read = fread(buffer, 1, BUFFER_SIZE, inputFile)) > 0)
    {
        total_bytes_processed += bytes_read;

        // XOR each byte
        for (size_t i = 0; i < bytes_read; i++)
        {
            buffer[i] = buffer[i] ^ key_arg[key_index % key_length];
            key_index++;
        }

        // Write buffer
        size_t bytes_written = fwrite(buffer, 1, bytes_read, outputFile);
        if (bytes_written < bytes_read)
        {
            fprintf(stderr, "\nError: Failed writing to output file '%s': ", output_filename);
            perror(NULL);

            fclose(inputFile);
            fclose(outputFile);

            exit(EXIT_OUTPUT_FILE_ERROR);
        }

        // --- Progress ---
        int current_percentage = 0;

        if (file_size > 0)
        {
            double percent_double = ((double)total_bytes_processed * 100.0) / file_size;
            current_percentage = (int)percent_double;
            if (current_percentage > 100)
                current_percentage = 100;
        }
        else if (file_size == 0)
        {
            current_percentage = 100;
        }

        if (current_percentage > last_reported_percentage)
        {
            fprintf(stderr, "Progress: %3d%%\r", current_percentage);
            last_reported_percentage = current_percentage;
        }
    }

    fprintf(stderr, "Progress: 100%%  \n");

    // Check Input Stream Error
    if (ferror(inputFile))
    {
        fprintf(stderr, "\nError: An error occurred while reading input file '%s': ", input_filename);
        perror(NULL);
        exit_status = EXIT_INPUT_FILE_ERROR;
    }

    // Check Output Stream Error
    if (ferror(outputFile))
    {
        fprintf(stderr, "\nError: An error occurred related to output file '%s': ", output_filename);
        perror(NULL);
        exit_status = EXIT_OUTPUT_FILE_ERROR;
    }

    // --- Cleanup ---
    printf("Debug: Reached cleanup section.\n");

    if (fclose(inputFile) != 0)
    {
        fprintf(stderr, "Error: Failed closing input file '%s': ", input_filename);
        perror(NULL);
        exit_status = EXIT_INPUT_FILE_ERROR;
    }
    else
    {
        printf("Debug: Input file closed.\n");
    }

    if (fclose(outputFile) != 0)
    {
        fprintf(stderr, "Error: Failed closing output file '%s': ", output_filename);
        perror(NULL);
        exit_status = EXIT_OUTPUT_FILE_ERROR;
    }
    else
    {
        printf("Debug: Output file closed.\n");
    }

    // --- Final Status Reporting ---
    if (exit_status == EXIT_SUCCESS)
    {
        printf("\nOperation completed successfully.\n");
    }
    else
    {
        fprintf(stderr, "\nOperation failed (exit code %d).\n", exit_status);

        if (exit_status == EXIT_USAGE_ERROR)
            fprintf(stderr, "Reason: Invalid usage or arguments.\n");
        else if (exit_status == EXIT_INPUT_FILE_ERROR)
            fprintf(stderr, "Reason: Input file error.\n");
        else if (exit_status == EXIT_OUTPUT_FILE_ERROR)
            fprintf(stderr, "Reason: Output file error.\n");
        else
            fprintf(stderr, "Reason: Unknown or general error.\n");
    }

    return exit_status;
}

void print_usage(const char *prog_name)
{
    fprintf(stderr, "Usage: %s <-e|-d> <key> <input_file> <output_file>\n", prog_name);
    fprintf(stderr, "Encrypts or decrypts a file using XOR cipher.\n\n");
    fprintf(stderr, "Options:\n");
    fprintf(stderr, "  -e          Encrypt mode\n");
    fprintf(stderr, "  -d          Decrypt mode\n");
    fprintf(stderr, "  -h, --help  Display this help message\n\n");
    fprintf(stderr, "Arguments:\n");
    fprintf(stderr, "  key         The secret key string (must not be empty)\n");
    fprintf(stderr, "  input_file  Path to the file to process\n");
    fprintf(stderr, "  output_file Path for the resulting file\n");
}
