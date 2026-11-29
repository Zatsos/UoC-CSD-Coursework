import hashlib

def hash_md5(data):
    md5 = hashlib.md5()
    md5.update(data.encode())
    return md5.hexdigest()

# Example usage
data = "Sensitive Data"
print(f"Original: {data}")
print(f"MD5 hash: {hash_md5(data)}")  # Insecure hash