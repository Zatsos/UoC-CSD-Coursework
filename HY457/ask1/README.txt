Assignment 1 - Cryptography & Security
Name: [Georgios Zacharakis]
AM: [4876]

Files:
- ceaser_cipher.c
- stream_cipher.c
- timing_attack.c
- secret_sharing.c
- Makefile
- README.txt

Compilation:
Run: make

This creates the executables:
- part2 
- part3
- part4
- part5

Execution:
./part2
./part3
./part4
./part5

Part 2:

Implements the Caesar cipher encryption and decryption algorithm using a shift key (0–25).
Uppercase and lowercase letters are preserved, while non-alphabetic characters remain unchanged.

Encryption shifts each letter forward by the key.
Decryption shifts each letter backward by the same key.

Two attack methods are implemented:

1. Brute-force attack:
   Tries all 26 possible keys and prints all candidate plaintexts.
   The correct plaintext can be identified by inspecting the outputs.

2. Frequency analysis attack:
   Automatically estimates the most likely key based on English letter frequency statistics.
   The implementation compares the frequency distribution of each possible decryption with standard English frequencies and selects the best match.

Notes:
- Frequency analysis works better on longer texts.
- For short ciphertexts, results may be inaccurate due to insufficient statistical data.
- In such cases, brute-force attack reliably reveals the correct plaintext.


Part 3:
Implements a stream cipher using XOR with a keystream produced by a seeded PRNG.
The same function is used for both encryption and decryption.
The program also demonstrates the danger of reusing the same seed, since this reuses the same keystream.

Part 4:
Implements a vulnerable password checking function that compares the password character by character and adds a delay after each correct character.
An attacker measures the execution time and recovers the password one character at a time.

Part 5:
Implements a simple secret sharing scheme based on the line y = ax + D.
Three points are generated as shares.
The secret D is reconstructed from any two shares.

Notes:
- Implemented in C using the standard library.
- Tested on Linux.