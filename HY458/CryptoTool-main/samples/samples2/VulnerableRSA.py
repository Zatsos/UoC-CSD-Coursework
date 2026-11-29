from Cryptodome.PublicKey import RSA
from Cryptodome.Cipher import PKCS1_OAEP

def rsa_encrypt_decrypt(data):
    # Generate a short RSA key pair (512 bits, insecure)
    key = RSA.generate(512)
    cipher = PKCS1_OAEP.new(key)
    
    # Encrypt
    encrypted = cipher.encrypt(data.encode())
    print(f"Encrypted: {encrypted}")
    
    # Decrypt
    decrypted = cipher.decrypt(encrypted).decode()
    print(f"Decrypted: {decrypted}")

# Example usage
data = "Sensitive Data"
rsa_encrypt_decrypt(data)