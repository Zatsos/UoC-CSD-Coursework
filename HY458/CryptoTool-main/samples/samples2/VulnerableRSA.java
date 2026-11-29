import java.security.*;
import javax.crypto.Cipher;

public class VulnerableRSA {
    public static void main(String[] args) throws Exception {
        String data = "SensitiveData";

        // Generate a short RSA key pair (512 bits, insecure)
        KeyPairGenerator keyGen = KeyPairGenerator.getInstance("RSA");
        keyGen.initialize(512);
        KeyPair pair = keyGen.generateKeyPair();

        // Encrypt
        Cipher cipher = Cipher.getInstance("RSA/ECB/PKCS1Padding");
        cipher.init(Cipher.ENCRYPT_MODE, pair.getPublic());
        byte[] encrypted = cipher.doFinal(data.getBytes());
        System.out.println("Encrypted: " + new String(encrypted));

        // Decrypt
        cipher.init(Cipher.DECRYPT_MODE, pair.getPrivate());
        byte[] decrypted = cipher.doFinal(encrypted);
        System.out.println("Decrypted: " + new String(decrypted));
    }
}