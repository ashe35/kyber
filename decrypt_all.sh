#!/bin/bash

# List of undecrypted ciphertexts
ciphertexts=(
    "1761048133"
    "1761048548"
    "1761051147"
    "1761051973"
)

# List of all secret keys
secret_keys=(
    "animal_secret.bin"
    "ashe_secret.bin"
    "chala_secret.bin"
    "computer_secret.bin"
    "haramaya_secret.bin"
    "health_secret.bin"
    "info_secret.bin"
    "insa_secret.bin"
    "mess_secret.bin"
    "name_secret.bin"
    "new_secret.bin"
    "pro_secret.bin"
    "rat_secret.bin"
    "security_secret.bin"
    "university_secret.bin"
)

echo "Attempting to decrypt remaining ciphertexts..."
echo

for ct in "${ciphertexts[@]}"; do
    echo "=== Trying ciphertext $ct ==="
    
    for sk in "${secret_keys[@]}"; do
        echo "Trying with $sk..."
        
        # Create input for the kyber program
        {
            echo "3"  # Choose decrypt option
            echo "$sk"
            echo "ciphertext_${ct}.bin"
            echo "encrypted_msg_${ct}.bin"
            echo "4"  # Exit
        } | ./kyber.exe 2>/dev/null | grep -A 2 "Decrypted message:"
        
        if [ $? -eq 0 ]; then
            echo "SUCCESS with $sk!"
            break
        fi
    done
    echo
done
