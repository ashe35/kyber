/*
 * interactive_kyber_enhanced.c
 *
 * Interactive Kyber KEM program with custom file naming and specific key selection.
 * Maintains interactive menu interface with enhanced file management.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <oqs/oqs.h>
#define MAX_MESSAGE_SIZE 1024
#define MAX_FILENAME_SIZE 256

/* Function to save binary data to file */
int save_to_file(const char *filename, const uint8_t *data, size_t len)
{
    FILE *f = fopen(filename, "wb");
    if (!f)
    {
        printf("Error: Could not open file %s for writing\n", filename);
        return -1;
    }

    size_t written = fwrite(data, 1, len, f);
    fclose(f);

    if (written != len)
    {
        printf("Error: Could not write all data to file %s\n", filename);
        return -1;
    }

    printf("Successfully saved %zu bytes to %s\n", len, filename);
    return 0;
}

/* Function to load binary data from file */
int load_from_file(const char *filename, uint8_t *data, size_t expected_len)
{
    FILE *f = fopen(filename, "rb");
    if (!f)
    {
        printf("Error: Could not open file %s for reading\n", filename);
        return -1;
    }

    size_t read_len = fread(data, 1, expected_len, f);
    fclose(f);

    if (read_len != expected_len)
    {
        printf("Error: Expected %zu bytes, but read %zu bytes from %s\n",
               expected_len, read_len, filename);
        return -1;
    }

    printf("Successfully loaded %zu bytes from %s\n", read_len, filename);
    return 0;
}

/* Function to print hex data */
void print_hex(const char *label, const uint8_t *data, size_t len, int max_display)
{
    printf("%s (%zu bytes): ", label, len);

    int display_len = (max_display > 0 && len > max_display) ? max_display : len;

    for (int i = 0; i < display_len; i++)
    {
        printf("%02X", data[i]);
    }

    if (max_display > 0 && len > max_display)
    {
        printf("... (truncated)");
    }

    printf("\n");
}

/* Function to get input string */
void get_input(const char *prompt, char *buffer, size_t buffer_size)
{
    printf("%s", prompt);
    fgets(buffer, buffer_size, stdin);

    // Remove newline if present
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n')
    {
        buffer[len - 1] = '\0';
    }
}

/* Generate Kyber key pair with custom name */
int generate_keys()
{
    char key_name[MAX_FILENAME_SIZE];

    printf("\n=== Generating Kyber-768 Key Pair ===\n");
    get_input("Enter name for the key pair: ", key_name, sizeof(key_name));

    if (strlen(key_name) == 0)
    {
        printf("Error: Key name cannot be empty\n");
        return -1;
    }

    printf("Generating key pair: %s\n", key_name);

    OQS_KEM *kem = OQS_KEM_new(OQS_KEM_alg_ml_kem_768);
    if (kem == NULL)
    {
        printf("Error: Kyber-768 not available\n");
        return -1;
    }

    uint8_t *public_key = malloc(kem->length_public_key);
    uint8_t *secret_key = malloc(kem->length_secret_key);

    if (!public_key || !secret_key)
    {
        printf("Error: Memory allocation failed\n");
        free(public_key);
        free(secret_key);
        OQS_KEM_free(kem);
        return -1;
    }

    OQS_STATUS rc = OQS_KEM_keypair(kem, public_key, secret_key);
    if (rc != OQS_SUCCESS)
    {
        printf("Error: Key generation failed\n");
        free(public_key);
        free(secret_key);
        OQS_KEM_free(kem);
        return -1;
    }

    // Create custom filenames
    char public_key_file[MAX_FILENAME_SIZE];
    char secret_key_file[MAX_FILENAME_SIZE];

    snprintf(public_key_file, sizeof(public_key_file), "%s_public.bin", key_name);
    snprintf(secret_key_file, sizeof(secret_key_file), "%s_secret.bin", key_name);

    // Check if files already exist
    FILE *test_file = fopen(public_key_file, "rb");
    if (test_file)
    {
        fclose(test_file);
        printf("Warning: Public key file %s already exists!\n", public_key_file);
        char overwrite[10];
        get_input("Do you want to overwrite it? (y/n): ", overwrite, sizeof(overwrite));
        if (overwrite[0] != 'y' && overwrite[0] != 'Y')
        {
            printf("Key generation cancelled\n");
            free(public_key);
            free(secret_key);
            OQS_KEM_free(kem);
            return -1;
        }
    }

    // Save keys to files
    if (save_to_file(public_key_file, public_key, kem->length_public_key) != 0 ||
        save_to_file(secret_key_file, secret_key, kem->length_secret_key) != 0)
    {
        free(public_key);
        free(secret_key);
        OQS_KEM_free(kem);
        return -1;
    }

    print_hex("Public Key", public_key, kem->length_public_key, 32);
    print_hex("Secret Key", secret_key, kem->length_secret_key, 32);

    printf("Keys generated and saved successfully!\n");
    printf("Public key saved to: %s\n", public_key_file);
    printf("Secret key saved to: %s\n", secret_key_file);

    free(public_key);
    free(secret_key);
    OQS_KEM_free(kem);
    return 0;
}

/* Encrypt a message using specified public key */
int encrypt_message()
{
    char public_key_file[MAX_FILENAME_SIZE];
    char message[MAX_MESSAGE_SIZE];

    printf("\n=== Encrypting Message ===\n");

    get_input("Enter public key filename: ", public_key_file, sizeof(public_key_file));
    if (strlen(public_key_file) == 0)
    {
        printf("Error: Public key filename cannot be empty\n");
        return -1;
    }

    get_input("Enter message to encrypt: ", message, sizeof(message));
    if (strlen(message) == 0)
    {
        printf("Error: Message cannot be empty\n");
        return -1;
    }

    printf("Using public key: %s\n", public_key_file);
    printf("Message: %s\n", message);

    size_t msg_len = strlen(message);

    OQS_KEM *kem = OQS_KEM_new(OQS_KEM_alg_ml_kem_768);
    if (kem == NULL)
    {
        printf("Error: Kyber-768 not available\n");
        return -1;
    }

    uint8_t *public_key = malloc(kem->length_public_key);
    uint8_t *ciphertext = malloc(kem->length_ciphertext);
    uint8_t *shared_secret = malloc(kem->length_shared_secret);

    if (!public_key || !ciphertext || !shared_secret)
    {
        printf("Error: Memory allocation failed\n");
        free(public_key);
        free(ciphertext);
        free(shared_secret);
        OQS_KEM_free(kem);
        return -1;
    }

    // Load public key
    if (load_from_file(public_key_file, public_key, kem->length_public_key) != 0)
    {
        printf("Error: Failed to load public key. Make sure the file exists and is valid.\n");
        free(public_key);
        free(ciphertext);
        free(shared_secret);
        OQS_KEM_free(kem);
        return -1;
    }

    // Perform KEM encapsulation
    OQS_STATUS rc = OQS_KEM_encaps(kem, ciphertext, shared_secret, public_key);
    if (rc != OQS_SUCCESS)
    {
        printf("Error: KEM encapsulation failed\n");
        free(public_key);
        free(ciphertext);
        free(shared_secret);
        OQS_KEM_free(kem);
        return -1;
    }

    // Simple XOR encryption with shared secret
    uint8_t *encrypted_msg = malloc(msg_len);
    if (!encrypted_msg)
    {
        printf("Error: Memory allocation failed\n");
        free(public_key);
        free(ciphertext);
        free(shared_secret);
        OQS_KEM_free(kem);
        return -1;
    }

    for (size_t i = 0; i < msg_len; i++)
    {
        encrypted_msg[i] = message[i] ^ shared_secret[i % kem->length_shared_secret];
    }

    // Generate unique filenames based on current timestamp
    char timestamp[32];
    snprintf(timestamp, sizeof(timestamp), "%ld", (long)time(NULL));

    char ciphertext_file[MAX_FILENAME_SIZE];
    char encrypted_file[MAX_FILENAME_SIZE];
    char length_file[MAX_FILENAME_SIZE];

    snprintf(ciphertext_file, sizeof(ciphertext_file), "ciphertext_%s.bin", timestamp);
    snprintf(encrypted_file, sizeof(encrypted_file), "encrypted_msg_%s.bin", timestamp);
    snprintf(length_file, sizeof(length_file), "msg_length_%s.txt", timestamp);

    // Save encrypted data
    if (save_to_file(ciphertext_file, ciphertext, kem->length_ciphertext) != 0 ||
        save_to_file(encrypted_file, encrypted_msg, msg_len) != 0)
    {
        free(public_key);
        free(ciphertext);
        free(shared_secret);
        free(encrypted_msg);
        OQS_KEM_free(kem);
        return -1;
    }

    // Save message length
    FILE *len_file = fopen(length_file, "w");
    if (len_file)
    {
        fprintf(len_file, "%zu", msg_len);
        fclose(len_file);
        printf("Message length saved to: %s\n", length_file);
    }

    print_hex("KEM Ciphertext", ciphertext, kem->length_ciphertext, 32);
    print_hex("Shared Secret", shared_secret, kem->length_shared_secret, 32);
    print_hex("Encrypted Message", encrypted_msg, msg_len, 32);

    printf("Message encrypted successfully!\n");
    printf("KEM ciphertext saved to: %s\n", ciphertext_file);
    printf("Encrypted message saved to: %s\n", encrypted_file);
    printf("\n*** IMPORTANT: Save these filenames for decryption ***\n");
    printf("Ciphertext file: %s\n", ciphertext_file);
    printf("Encrypted message file: %s\n", encrypted_file);

    free(public_key);
    free(ciphertext);
    free(shared_secret);
    free(encrypted_msg);
    OQS_KEM_free(kem);
    return 0;
}

/* Decrypt a message using specified secret key and ciphertext files */
int decrypt_message()
{
    char secret_key_file[MAX_FILENAME_SIZE];
    char ciphertext_file[MAX_FILENAME_SIZE];
    char encrypted_msg_file[MAX_FILENAME_SIZE];

    printf("\n=== Decrypting Message ===\n");

    get_input("Enter secret key filename: ", secret_key_file, sizeof(secret_key_file));
    if (strlen(secret_key_file) == 0)
    {
        printf("Error: Secret key filename cannot be empty\n");
        return -1;
    }

    get_input("Enter ciphertext filename: ", ciphertext_file, sizeof(ciphertext_file));
    if (strlen(ciphertext_file) == 0)
    {
        printf("Error: Ciphertext filename cannot be empty\n");
        return -1;
    }

    get_input("Enter encrypted message filename: ", encrypted_msg_file, sizeof(encrypted_msg_file));
    if (strlen(encrypted_msg_file) == 0)
    {
        printf("Error: Encrypted message filename cannot be empty\n");
        return -1;
    }

    printf("Using secret key: %s\n", secret_key_file);
    printf("Using ciphertext: %s\n", ciphertext_file);
    printf("Using encrypted message: %s\n", encrypted_msg_file);

    OQS_KEM *kem = OQS_KEM_new(OQS_KEM_alg_ml_kem_768);
    if (kem == NULL)
    {
        printf("Error: Kyber-768 not available\n");
        return -1;
    }

    // Extract timestamp from encrypted message filename to find length file
    char length_file[MAX_FILENAME_SIZE];
    const char *timestamp_start = strstr(encrypted_msg_file, "encrypted_msg_");
    if (timestamp_start)
    {
        timestamp_start += strlen("encrypted_msg_");
        const char *timestamp_end = strstr(timestamp_start, ".bin");
        if (timestamp_end)
        {
            int timestamp_len = timestamp_end - timestamp_start;
            snprintf(length_file, sizeof(length_file), "msg_length_%.*s.txt", timestamp_len, timestamp_start);
        }
        else
        {
            printf("Warning: Could not extract timestamp from filename, using default\n");
            strcpy(length_file, "msg_length.txt");
        }
    }
    else
    {
        printf("Warning: Encrypted message filename format not recognized, trying manual input\n");
        get_input("Enter message length filename (or press Enter to try default): ", length_file, sizeof(length_file));
        if (strlen(length_file) == 0)
        {
            strcpy(length_file, "msg_length.txt");
        }
    }

    // Get message length
    size_t msg_len = 0;
    FILE *len_file = fopen(length_file, "r");
    if (!len_file || fscanf(len_file, "%zu", &msg_len) != 1)
    {
        printf("Error: Could not read message length from %s\n", length_file);
        if (len_file)
            fclose(len_file);

        // Try manual input
        printf("Enter message length manually: ");
        if (scanf("%zu", &msg_len) != 1 || msg_len == 0)
        {
            printf("Error: Invalid message length\n");
            OQS_KEM_free(kem);
            return -1;
        }
        // Clear input buffer
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;
    }
    else
    {
        fclose(len_file);
    }

    printf("Message length: %zu bytes\n", msg_len);

    uint8_t *secret_key = malloc(kem->length_secret_key);
    uint8_t *ciphertext = malloc(kem->length_ciphertext);
    uint8_t *shared_secret = malloc(kem->length_shared_secret);
    uint8_t *encrypted_msg = malloc(msg_len);

    if (!secret_key || !ciphertext || !shared_secret || !encrypted_msg)
    {
        printf("Error: Memory allocation failed\n");
        free(secret_key);
        free(ciphertext);
        free(shared_secret);
        free(encrypted_msg);
        OQS_KEM_free(kem);
        return -1;
    }

    // Load secret key and encrypted data
    if (load_from_file(secret_key_file, secret_key, kem->length_secret_key) != 0 ||
        load_from_file(ciphertext_file, ciphertext, kem->length_ciphertext) != 0 ||
        load_from_file(encrypted_msg_file, encrypted_msg, msg_len) != 0)
    {
        printf("Error: Failed to load one or more files. Check that all files exist and are valid.\n");
        free(secret_key);
        free(ciphertext);
        free(shared_secret);
        free(encrypted_msg);
        OQS_KEM_free(kem);
        return -1;
    }

    // Perform KEM decapsulation
    OQS_STATUS rc = OQS_KEM_decaps(kem, shared_secret, ciphertext, secret_key);
    if (rc != OQS_SUCCESS)
    {
        printf("Error: KEM decapsulation failed - check that the secret key matches the public key used for encryption\n");
        free(secret_key);
        free(ciphertext);
        free(shared_secret);
        free(encrypted_msg);
        OQS_KEM_free(kem);
        return -1;
    }

    // Decrypt message using XOR with shared secret
    char *decrypted_msg = malloc(msg_len + 1);
    if (!decrypted_msg)
    {
        printf("Error: Memory allocation failed\n");
        free(secret_key);
        free(ciphertext);
        free(shared_secret);
        free(encrypted_msg);
        OQS_KEM_free(kem);
        return -1;
    }

    for (size_t i = 0; i < msg_len; i++)
    {
        decrypted_msg[i] = encrypted_msg[i] ^ shared_secret[i % kem->length_shared_secret];
    }
    decrypted_msg[msg_len] = '\0';

    print_hex("Recovered Shared Secret", shared_secret, kem->length_shared_secret, 32);
    printf("Decrypted message: %s\n", decrypted_msg);

    // Generate unique decrypted filename
    char timestamp[32];
    snprintf(timestamp, sizeof(timestamp), "%ld", (long)time(NULL));
    char decrypted_file[MAX_FILENAME_SIZE];
    snprintf(decrypted_file, sizeof(decrypted_file), "decrypted_%s.txt", timestamp);

    // Save decrypted message
    FILE *dec_file = fopen(decrypted_file, "w");
    if (dec_file)
    {
        fprintf(dec_file, "%s", decrypted_msg);
        fclose(dec_file);
        printf("Decrypted message saved to: %s\n", decrypted_file);
    }

    free(secret_key);
    free(ciphertext);
    free(shared_secret);
    free(encrypted_msg);
    free(decrypted_msg);
    OQS_KEM_free(kem);
    return 0;
}

void print_menu()
{
    printf("\n=== Enhanced Kyber KEM Interactive Demo ===\n");
    printf("1. Generate Key Pair (with custom name)\n");
    printf("2. Encrypt Message (with specific public key)\n");
    printf("3. Decrypt Message (with specific secret key and ciphertext)\n");
    printf("4. Exit\n");
    printf("Choose an option (1-4): ");
}

int main(void)
{
    OQS_init();

    int choice;
    bool running = true;

    printf("Welcome to the Enhanced Interactive Kyber KEM Demo!\n");
    printf("This program demonstrates post-quantum key encapsulation with file management.\n");
    printf("\nFeatures:\n");
    printf("- Custom key pair names (no overwriting)\n");
    printf("- Choose specific public key for encryption\n");
    printf("- Choose specific secret key and ciphertext for decryption\n");
    printf("- Unique timestamped output files\n");

    while (running)
    {
        print_menu();

        if (scanf("%d", &choice) != 1)
        {
            printf("Error: Invalid input. Please enter a number.\n");
            // Clear input buffer
            int c;
            while ((c = getchar()) != '\n' && c != EOF)
                ;
            continue;
        }

        // Clear input buffer
        int c;
        while ((c = getchar()) != '\n' && c != EOF)
            ;

        switch (choice)
        {
        case 1:
            generate_keys();
            break;
        case 2:
            encrypt_message();
            break;
        case 3:
            decrypt_message();
            break;
        case 4:
            printf("Goodbye!\n");
            running = false;
            break;
        default:
            printf("Invalid choice. Please select 1-4.\n");
            break;
        }
    }

    OQS_destroy();
     return EXIT_SUCCESS;
}
//gcc kyber.c -o kyber.exe -I/mingw64/include -L/mingw64/lib -loqs
//.\kyber.exe2