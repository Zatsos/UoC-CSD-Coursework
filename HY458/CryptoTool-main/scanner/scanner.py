import os
import re
import time
import db.database

# Updated detection rules with AES ECB mode improvements
DETECTION_RULES = [
    {
        "name": "Weak DES Usage",
        "pattern": r"DES\.new\(|DES_set_key_checked|Cipher\.getInstance\(\"DES\"|SecretKeySpec.*DES",
        "risk_level": "High",
        "description": "Usage of DES detected. It is insecure due to its small key size."
    },
    {
        "name": "MD5 Usage",
        "pattern": r"MD5|md5_init|MessageDigest\.getInstance\(\"MD5\"",
        "risk_level": "Medium",
        "description": "MD5 is outdated and vulnerable to collision attacks. Use a more secure hash function."
    },
    {
        "name": "SHA-1 Usage",
        "pattern": r"SHA1|sha1_init|MessageDigest\.getInstance\(\"SHA-1\"",
        "risk_level": "Low",
        "description": "SHA-1 is vulnerable to collision attacks. Replace it with SHA-256 or stronger."
    },
    {
        "name": "RSA-512 Usage",
        "pattern": r"RSA.*512|KeyPairGenerator\.getInstance\(\"RSA\".*512",
        "risk_level": "High",
        "description": "Weak RSA key size (512 bits) detected. Use 2048 bits or higher for security."
    },
    {
        "name": "Weak RSA Key (1024-bit)",
        "pattern": r"RSA.*1024|KeyPairGenerator\.getInstance\(\"RSA\".*1024",
        "risk_level": "Medium",
        "description": "RSA 1024-bit keys are not secure for long-term use. Use RSA-2048 or higher."
    },
    {
        "name": "Insecure AES Mode (ECB)",
        "pattern": (
            r"AES\.new\([^,]+,\s*AES\.MODE_ECB"  # Python: AES.MODE_ECB
            r"|Cipher\.getInstance\(\"AES/ECB/.*\""  # Java: AES/ECB/PKCS5Padding
            r"|AES_ecb_encrypt\s*\("  # C: AES_ecb_encrypt()
        ),
        "risk_level": "Medium",
        "description": "ECB mode detected for AES. It is insecure and leaks patterns in encrypted data."
    },
    {
        "name": "Hardcoded Cryptographic Key",
        "pattern": r"(?i)(key\s*=\s*[\"']?[A-Fa-f0-9]{16,64}[\"']?)",
        "risk_level": "High",
        "description": "Hardcoded encryption keys detected. Use a secure key management system."
    },
    {
        "name": "Use of Outdated TLS Versions",
        "pattern": r"TLSv1[_\.]0|TLSv1[_\.]1|TLSv1_0_method\(\)|TLSv1_1_method\(\)",
        "risk_level": "High",
        "description": "TLS 1.0 and 1.1 are outdated and insecure. Use TLS 1.2 or higher."
    },
    {
        "name": "Non-Constant Time Password Comparison",
        "pattern": r"if\s+[a-zA-Z0-9_]+\s*==\s*[a-zA-Z0-9_\"']+",
        "risk_level": "Medium",
        "description": "Direct password comparison detected. Use constant-time comparison to prevent timing attacks."
    },
    {
        "name": "Predictable Random Number Generation",
        "pattern": r"rand\(\)|srand\(time\(NULL\)\)|random\.random\(\)",
        "risk_level": "Medium",
        "description": "Insecure random number generation detected. Use cryptographically secure alternatives."
    }
]

def scan_folder(folder_path, progress_var=None):
    """
    Recursively scans a given path for cryptographic vulnerabilities in .py, .c, and .java files.
    Updates progress dynamically if progress_var is provided.
    """
    results = []
    total_files = sum(len(files) for _, _, files in os.walk(folder_path))  # Count all files in subdirectories
    processed_files = 0

    # Walk through all directories and files recursively
    for root, _, files in os.walk(folder_path):
        for file in files:
            file_path = os.path.join(root, file)
            # Scan only .py, .c, and .java files
            if file.endswith((".py", ".c", ".java")):
                try:
                    print(f"Scanning file: {file_path}")  # Debugging output
                    with open(file_path, "r", encoding="utf-8", errors="ignore") as f:
                        content = f.read()

                        # Apply detection rules
                        for rule in DETECTION_RULES:
                            matches = re.finditer(rule["pattern"], content)
                            seen_lines = set()  # Track already-detected lines
                            for match in matches:
                                line_number = content[:match.start()].count("\n") + 1
                                if line_number not in seen_lines:  # Avoid duplicates
                                    results.append({
                                        "filename": file,
                                        "file_path": file_path,  # Full path included
                                        "language": file.split(".")[-1],
                                        "vulnerability": rule["name"],
                                        "risk_level": rule["risk_level"],
                                        "description": rule["description"],
                                        "line_number": line_number
                                    })
                                    seen_lines.add(line_number)

                except Exception as e:
                    print(f"Error scanning file {file_path}: {e}")

            # Update progress
            processed_files += 1
            if progress_var:
                progress_var.set((processed_files / total_files) * 100)
                print(f"Progress: {processed_files}/{total_files}")  # Debugging output

            time.sleep(0.1)  # Introduce a small delay for UI responsiveness

    return results
