import os
import re
from scanner.scanner import scan_folder
from db.database import save_scan_results

# Suggested replacements for weak cryptography
REPLACEMENT_RULES = {
    "Weak DES Usage": {
        "replacement": "AES-256",
        "description": "Replace DES with AES-256 for secure encryption.",
        "automatable": False  # Requires manual intervention for key handling.
    },
    "MD5 Usage": {
        "replacement": "SHA-256",
        "description": "Replace MD5 with SHA-256 for secure hashing.",
        "automatable": True
    },
    "SHA-1 Usage": {
        "replacement": "SHA-256",
        "description": "Replace SHA-1 with SHA-256 for stronger hashing.",
        "automatable": True
    },
    "RSA-512 Usage": {
        "replacement": "RSA-2048",
        "description": "Replace RSA-512 with RSA-2048 for secure key exchanges.",
        "automatable": False  # Requires manual reconfiguration for key generation.
    },
    "Insecure AES Mode (ECB)": {
        "replacement": "AES-GCM",
        "description": "Switch to AES-GCM for secure encryption.",
        "automatable": True
    }
}

def simulate_migration(results):
    """
    Simulate cryptographic migration on a list of results and apply automated fixes where possible.
    """
    # Count unique files with vulnerabilities
    total_vulnerable_files = len(set(result["file_path"] for result in results))
    automatically_fixed = 0
    fixed_files = set()  # Track unique fixed files
    manual_fix_files = set()  # Track files requiring manual fixes

    for result in results:
        file_path = result["file_path"]  # Full file path
        folder_path = os.path.dirname(file_path)
        filename = os.path.basename(file_path)
        vulnerability = result["vulnerability"]

        # Check if this vulnerability can be fixed automatically
        if vulnerability in REPLACEMENT_RULES:
            rule = REPLACEMENT_RULES[vulnerability]
            if rule["automatable"]:
                # Attempt an automated fix if the file has not been fixed yet
                if file_path not in fixed_files:
                    fixed = apply_automated_fix(folder_path, filename, vulnerability, rule["replacement"])
                    if fixed:
                        automatically_fixed += 1
                        fixed_files.add(file_path)  # Mark this file as fixed
            else:
                manual_fix_files.add(file_path)  # Mark this file for manual fixes
        else:
            manual_fix_files.add(file_path)  # Mark this file for manual fixes

    # Return the statistics
    return {
        "total_vulnerable_files": total_vulnerable_files,
        "automatically_fixed": len(fixed_files),  # Count unique fixed files
        "pending_manual_fixes": len(manual_fix_files),  # Count unique files requiring manual fixes
        "fixed_files": list(fixed_files)  # Return as a list for logging
    }



def apply_automated_fix(folder_path, filename, vulnerability, replacement):
    """
    Apply an automated fix to a file if possible.
    """
    file_path = os.path.join(folder_path, filename)
    try:
        # Read the file content
        with open(file_path, "r", encoding="utf-8") as file:
            content = file.read()

        # Apply specific replacement logic based on file type
        if filename.endswith(".py"):
            # Python-specific fixes
            if vulnerability == "MD5 Usage":
                content = re.sub(r"hashlib\.md5", "hashlib.sha256", content)
            elif vulnerability == "SHA-1 Usage":
                content = re.sub(r"hashlib\.sha1", "hashlib.sha256", content)
            elif vulnerability == "Insecure AES Mode (ECB)":
                # Replace AES.MODE_ECB with AES.MODE_GCM
                content = re.sub(r"AES\.MODE_ECB", "AES.MODE_GCM", content)

        elif filename.endswith(".java"):
            # Java-specific fixes
            if vulnerability == "MD5 Usage":
                content = re.sub(r'MessageDigest\.getInstance\("MD5"\)', 'MessageDigest.getInstance("SHA-256")', content)
            elif vulnerability == "SHA-1 Usage":
                content = re.sub(r'MessageDigest\.getInstance\("SHA-1"\)', 'MessageDigest.getInstance("SHA-256")', content)
            elif vulnerability == "Insecure AES Mode (ECB)":
                # Replace "AES/ECB/PKCS5Padding" with "AES/GCM/NoPadding"
                content = re.sub(r'"AES/ECB/PKCS5Padding"', '"AES/GCM/NoPadding"', content)

        elif filename.endswith(".c"):
            # C-specific fixes
            if vulnerability == "MD5 Usage":
                content = re.sub(r'MD5\(', 'SHA256(', content)
                content = re.sub(r'MD5_Init', 'SHA256_Init', content)
                content = re.sub(r'MD5_Update', 'SHA256_Update', content)
                content = re.sub(r'MD5_Final', 'SHA256_Final', content)
                content = re.sub(r'MD5_DIGEST_LENGTH', 'SHA256_DIGEST_LENGTH', content)
                content = re.sub(r'#include <openssl/md5.h>', '#include <openssl/sha.h>', content)
            elif vulnerability == "SHA-1 Usage":
                content = re.sub(r'SHA1\(', 'SHA256(', content)
                content = re.sub(r'SHA1_Init', 'SHA256_Init', content)
                content = re.sub(r'SHA1_Update', 'SHA256_Update', content)
                content = re.sub(r'SHA1_Final', 'SHA256_Final', content)
                content = re.sub(r'SHA_DIGEST_LENGTH', 'SHA256_DIGEST_LENGTH', content)
                content = re.sub(r'#include <openssl/sha1.h>', '#include <openssl/sha.h>', content)
            elif vulnerability == "Insecure AES Mode (ECB)":
                if vulnerability == "Insecure AES Mode (ECB)":
                # Ensure we include EVP headers without removing <openssl/aes.h>
                    if "#include <openssl/evp.h>" not in content:
                        content = content.replace("#include <openssl/aes.h>", "#include <openssl/aes.h>\n#include <openssl/evp.h>\n#include <openssl/rand.h>")

                # Define ctx and len variables
                    if "EVP_CIPHER_CTX *ctx" not in content:
                        content = content.replace("int main()", "EVP_CIPHER_CTX *ctx;\nint len;\nint main()")

                # Replace AES ECB encryption with AES GCM encryption
                content = re.sub(r'AES_ecb_encrypt\s*\(.*?\);', """
                ctx = EVP_CIPHER_CTX_new();
                unsigned char key[32], iv[12];
                RAND_bytes(key, sizeof(key));
                RAND_bytes(iv, sizeof(iv));

                EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), NULL, key, iv);
                EVP_EncryptUpdate(ctx, output, &len, input, AES_BLOCK_SIZE);
                EVP_EncryptFinal_ex(ctx, output + len, &len);
                EVP_CIPHER_CTX_free(ctx);
                """, content)

        # Write the modified content back to the file
        with open(file_path, "w", encoding="utf-8") as file:
            file.write(content)

        print(f"Automated fix applied to {filename}: {vulnerability} → {replacement}")
        return True
    except Exception as e:
        print(f"Failed to fix {filename}: {e}")
        return False




def run_scan_and_simulation(folder_path):
    """
    Perform a scan, save results, and simulate migration.
    """
    print(f"Scanning folder: {folder_path}")

    # Scan the folder
    scan_results = scan_folder(folder_path)
    print(f"Scan completed. Found {len(scan_results)} vulnerabilities.")

    # Save results to the database
    save_scan_results(scan_results)
    print("Scan results saved to the database.")

    # Simulate migration
    stats = simulate_migration(scan_results)
    print("Migration simulation completed.")

    # Print summary
    print(f"Total unique files with vulnerabilities: {stats['total_vulnerable_files']}")
    print(f"Automatically fixed files: {stats['automatically_fixed']}")
    print(f"Pending manual fixes: {stats['pending_manual_fixes']}")

    # Print fixed files for verification
    if stats["fixed_files"]:
        print("\nAutomatically Fixed Files:")
        for fixed_file in stats["fixed_files"]:
            print(f"  - {fixed_file}")
    else:
        print("No files were automatically fixed.")
def identify_manual_changes(results):
    """
    Identifies files that need manual changes and can't be automatically fixed.
    Returns a list of dictionaries containing file paths and change details.
    """
    manual_changes_needed = []
    non_automatable = {
        "Weak DES Usage": {
            "reason": "DES to AES-256 conversion requires manual key size and mode changes",
            "suggestion": "Replace with AES-256 in GCM mode and update key handling"
        },
        "RSA-512 Usage": {
            "reason": "RSA key size changes require regeneration of keys",
            "suggestion": "Increase key size to 2048 bits minimum"
        }
    }
    
    for result in results:
        if result["vulnerability"] in non_automatable:
            manual_changes_needed.append({
                "file_path": result["file_path"],
                "line_number": result["line_number"],
                "vulnerability": result["vulnerability"],
                "reason": non_automatable[result["vulnerability"]]["reason"],
                "suggestion": non_automatable[result["vulnerability"]]["suggestion"]
            })
    
    return manual_changes_needed       

# Example usage
if __name__ == "__main__":
    folder = r"C:\Users\Dell\Desktop\hy458\project"  # Replace with your folder path
    run_scan_and_simulation(folder)

