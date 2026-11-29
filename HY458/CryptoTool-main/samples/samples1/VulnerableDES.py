# Vulnerable Python Code: Weak Encryption (Hardcoded Key and Weak Algorithm)
from Cryptodome.Cipher import DES


def encrypt_data(data):
    key = b'weakkey!'  # Hardcoded weak key (8 bytes for DES)
    cipher = DES.new(key, DES.MODE_ECB)  # ECB mode lacks IV and is insecure
    while len(data) % 8 != 0:
        data += ' '  # Pad data to be a multiple of 8 bytes
    return cipher.encrypt(data.encode())

def decrypt_data(encrypted_data):
    key = b'weakkey!'  # Same hardcoded key
    cipher = DES.new(key, DES.MODE_ECB)
    return cipher.decrypt(encrypted_data).decode().strip()

# Example usage
data = "Sensitive Data"
enc = encrypt_data(data)
print(f"Encrypted: {enc}")
print(f"Decrypted: {decrypt_data(enc)}")