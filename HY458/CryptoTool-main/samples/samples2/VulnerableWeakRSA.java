import java.security.*;

public class VulnerableWeakRSA {
    public static void main(String[] args) throws Exception {
        // Weak RSA key (1024-bit)
        KeyPairGenerator keyGen = KeyPairGenerator.getInstance("RSA");
        keyGen.initialize(1024);  // Insecure key size
        KeyPair pair = keyGen.generateKeyPair();

        System.out.println("RSA 1024-bit key generated. (Weak)");
    }
}
