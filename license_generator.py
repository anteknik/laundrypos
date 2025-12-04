import datetime
import sys

# Simple XOR Key (Must match C code)
XOR_KEY = 0x5A

def encrypt_decrypt(input_str):
    return ''.join([chr(ord(c) ^ XOR_KEY) for c in input_str])

def generate_license(days_valid):
    now = datetime.datetime.now()
    date_str = now.strftime("%Y%m%d")
    
    # Format: YYYYMMDD|DAYS|SIGNATURE
    # Signature is just a simple checksum for integrity
    raw_data = f"{date_str}|{days_valid}"
    checksum = sum(ord(c) for c in raw_data) % 100
    
    full_data = f"{raw_data}|{checksum}"
    encrypted = encrypt_decrypt(full_data)
    
    # Convert to Hex for safe file storage
    hex_output = encrypted.encode('utf-8').hex()
    return hex_output

if __name__ == "__main__":
    print("--- License Generator ---")
    try:
        days = input("Enter days valid (9999 for lifetime): ")
        license_key = generate_license(days)
        
        with open("license.key", "w") as f:
            f.write(license_key)
            
        print(f"License generated and saved to license.key")
        print(f"Key: {license_key}")
    except Exception as e:
        print(f"Error: {e}")
