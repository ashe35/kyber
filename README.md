# Kyber KEM - Interactive Post-Quantum Cryptography Tool

## Overview
Interactive implementation of **ML-KEM-768 (Kyber-768)**, a post-quantum key encapsulation mechanism designed to resist attacks from quantum computers.

## Algorithm
- **Type:** Key Encapsulation Mechanism (KEM)
- **Security Level:** NIST Level 3 (equivalent to AES-192)
- **Variant:** Kyber-768
- **Library:** liboqs (Open Quantum Safe)

---

## Features
- Custom key pair generation with user-defined names
- Public key encryption with KEM + XOR cipher
- Secret key decryption with automatic file detection
- Timestamped output files for operation tracking
- Interactive menu-driven interface
- File existence checks to prevent overwriting

---

## Functions Reference

### Utility Functions

#### `save_to_file(filename, data, len)`
Saves binary data to a file.
- **Parameters:** filename, data buffer, data length
- **Returns:** 0 on success, -1 on failure
- **Usage:** Storing keys, ciphertexts, encrypted messages

#### `load_from_file(filename, data, expected_len)`
Loads binary data from a file with length validation.
- **Parameters:** filename, data buffer, expected length
- **Returns:** 0 on success, -1 on failure
- **Validation:** Ensures file size matches expected size

#### `print_hex(label, data, len, max_display)`
Displays binary data in hexadecimal format.
- **Parameters:** label, data, length, max bytes to display
- **Behavior:** Truncates output with "..." if data exceeds max_display

#### `get_input(prompt, buffer, buffer_size)`
Interactive user input helper with automatic newline stripping.

---

## Main Operations

### 1. Generate Key Pair
**Function:** `generate_keys()`

**Purpose:** Creates a Kyber-768 public/secret key pair

**Process:**
1. Prompts user for key pair name
2. Generates quantum-resistant keys:
   - Public key: 1184 bytes
   - Secret key: 2400 bytes
3. Checks for existing files (prevents accidental overwrite)
4. Saves as `{name}_public.bin` and `{name}_secret.bin`
5. Displays first 32 bytes of each key in hex

**Example:**
```
Enter name for key pair: alice
Keys saved:
- alice_public.bin
- alice_secret.bin
```

---

### 2. Encrypt Message
**Function:** `encrypt_message()`

**Purpose:** Encrypts plaintext using hybrid KEM + symmetric encryption

**Process:**
1. User provides public key filename (e.g., `bob_public.bin`)
2. User enters plaintext message
3. **KEM Encapsulation:**
   - Generates random shared secret (32 bytes)
   - Creates ciphertext (1088 bytes) encapsulating the secret
4. **Symmetric Encryption:**
   - XORs message with shared secret (repeated cyclically)
5. Saves three timestamped files:
   - `ciphertext_{timestamp}.bin` - KEM ciphertext
   - `encrypted_msg_{timestamp}.bin` - XOR-encrypted message
   - `msg_length_{timestamp}.txt` - Message length metadata

**Encryption Flow:**
```
Public Key → KEM Encaps → Shared Secret + Ciphertext
Message ⊕ Shared Secret → Encrypted Message
```

**Example:**
```
Enter public key filename: bob_public.bin
Enter message: Hello World
Saved:
- ciphertext_1761048133.bin
- encrypted_msg_1761048133.bin
- msg_length_1761048133.txt
```

---

### 3. Decrypt Message
**Function:** `decrypt_message()`

**Purpose:** Decrypts ciphertext using the corresponding secret key

**Process:**
1. User provides:
   - Secret key filename (must match original public key)
   - Ciphertext filename
   - Encrypted message filename
2. Automatically locates `msg_length_{timestamp}.txt`
3. **KEM Decapsulation:**
   - Recovers shared secret from ciphertext using secret key
4. **Symmetric Decryption:**
   - XORs encrypted message with recovered shared secret
5. Saves result as `decrypted_{timestamp}.txt`

**Decryption Flow:**
```
Secret Key + Ciphertext → KEM Decaps → Shared Secret
Encrypted Message ⊕ Shared Secret → Original Message
```

**Critical:** The secret key MUST correspond to the public key used during encryption.

**Example:**
```
Enter secret key filename: bob_secret.bin
Enter ciphertext filename: ciphertext_1761048133.bin
Enter encrypted message filename: encrypted_msg_1761048133.bin
Decrypted message: Hello World
Saved: decrypted_1761074229.txt
```

---

## Security Architecture

### Hybrid Encryption Model
Combines post-quantum KEM with symmetric encryption:

1. **KEM (Key Encapsulation):** Establishes shared secret resistant to quantum attacks
2. **Symmetric Cipher (XOR):** Encrypts actual message data

**Why Hybrid?**
- KEM provides quantum-resistant key exchange
- Symmetric encryption provides efficient bulk data encryption
- XOR cipher is simple but sufficient when combined with strong KEM

### Key Sizes
- **Public Key:** 1184 bytes
- **Secret Key:** 2400 bytes
- **Ciphertext:** 1088 bytes
- **Shared Secret:** 32 bytes

---

## File Naming Convention

### Keys
- Format: `{custom_name}_{public|secret}.bin`
- Examples: `alice_public.bin`, `bob_secret.bin`

### Encrypted Data
- Format: `{type}_{unix_timestamp}.bin`
- Examples: `ciphertext_1761048133.bin`, `encrypted_msg_1761048133.bin`

### Decrypted Output
- Format: `decrypted_{unix_timestamp}.txt`
- Example: `decrypted_1761074229.txt`

### Metadata
- Format: `msg_length_{unix_timestamp}.txt`
- Content: Plain text integer representing message length

---

## Compilation

### Requirements
- GCC or compatible C compiler
- liboqs (Open Quantum Safe library)
- MinGW64 (for Windows builds)

### Build Command
```bash
gcc kyber.c -o kyber.exe -I/mingw64/include -L/mingw64/lib -loqs
```

### Running
```bash
./kyber.exe
```

---

## Usage Workflow

### Scenario: Alice sends encrypted message to Bob

1. **Bob generates his key pair:**
   ```
   Option 1 → Enter name: bob
   Creates: bob_public.bin, bob_secret.bin
   ```

2. **Alice encrypts message for Bob:**
   ```
   Option 2 → Enter public key: bob_public.bin
   Enter message: Secret mission briefing
   Creates: ciphertext_X.bin, encrypted_msg_X.bin, msg_length_X.txt
   ```

3. **Alice sends to Bob:** `ciphertext_X.bin` + `encrypted_msg_X.bin`

4. **Bob decrypts with his secret key:**
   ```
   Option 3 → Enter secret key: bob_secret.bin
   Enter ciphertext: ciphertext_X.bin
   Enter encrypted message: encrypted_msg_X.bin
   Output: Secret mission briefing
   ```

---

## Security Notes

### Quantum Resistance
- Kyber-768 is designed to withstand attacks from quantum computers
- Based on Learning With Errors (LWE) problem
- Selected by NIST for post-quantum cryptography standardization

### XOR Cipher Security
- XOR alone is NOT secure
- Security comes from quantum-resistant shared secret generation
- Shared secret is cryptographically random and unique per message

### Operational Security
- Keep secret keys secure (2400 bytes of sensitive data)
- Public keys can be freely distributed
- Ciphertext files are safe to transmit over insecure channels
- Timestamp-based naming helps track encryption operations

### Limitations
- XOR cipher reuses shared secret for messages longer than 32 bytes (weak)
- No authentication/integrity checking (vulnerable to tampering)
- No forward secrecy (compromised secret key decrypts all past messages)

**Recommendation:** For production use, implement AEAD (Authenticated Encryption with Associated Data) instead of XOR.

---

## Troubleshooting

### "Could not open file X for reading"
- Verify file exists in current directory
- Check filename spelling and extension

### "Expected X bytes, but read Y bytes"
- File may be corrupted
- Wrong file type selected
- Ensure files match the Kyber-768 specification

### "KEM decapsulation failed"
- Secret key doesn't match the public key used for encryption
- Ciphertext is corrupted or incorrect
- Files may have been swapped

### Decrypted message is garbage
- Wrong secret key used
- Ciphertext/encrypted message mismatch
- File corruption during transmission

---

## License
SPDX-License-Identifier: MIT

---

## References
- [NIST Post-Quantum Cryptography](https://csrc.nist.gov/projects/post-quantum-cryptography)
- [liboqs Documentation](https://openquantumsafe.org/)
- [Kyber Specification](https://pq-crystals.org/kyber/)
