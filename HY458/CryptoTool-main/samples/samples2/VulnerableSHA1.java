import java.security.MessageDigest;

public class VulnerableSHA1 {
    public static void main(String[] args) throws Exception {
        String data = "SensitiveData";
        MessageDigest sha1 = MessageDigest.getInstance("SHA-1");
        byte[] digest = sha1.digest(data.getBytes());

        System.out.print("SHA-1 hash: ");
        for (byte b : digest) {
            System.out.printf("%02x", b);
        }
        System.out.println();
    }
}