import hashlib

# Hardcoded cryptographic key (insecure)
KEY = "1234567890abcdef1234567890abcdef"  # 32-byte AES key

def encrypt(data):
    encrypted = "".join(chr(ord(c) ^ ord(KEY[i % len(KEY)])) for i, c in enumerate(data))
    return encrypted

data = "Sensitive Data"
encrypted_data = encrypt(data)
print(f"Encrypted: {encrypted_data}")
