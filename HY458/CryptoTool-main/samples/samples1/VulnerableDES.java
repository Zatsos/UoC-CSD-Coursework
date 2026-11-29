import javax.crypto.Cipher;
import javax.crypto.spec.SecretKeySpec;

public class VulnerableDES {
    public static void main(String[] args) throws Exception {
        String key = "12345678"; // Hardcoded weak key (8 bytes for DES)
        String data = "SensitiveData";

        SecretKeySpec secretKey = new SecretKeySpec(key.getBytes(), "DES");
        Cipher cipher = Cipher.getInstance("DES/ECB/PKCS5Padding"); // ECB mode is insecure

        // Encrypt
        cipher.init(Cipher.ENCRYPT_MODE, secretKey);
        byte[] encrypted = cipher.doFinal(data.getBytes());
        System.out.println("Encrypted: " + new String(encrypted));

        // Decrypt
        cipher.init(Cipher.DECRYPT_MODE, secretKey);
        byte[] decrypted = cipher.doFinal(encrypted);
        System.out.println("Decrypted: " + new String(decrypted));
    }
}
