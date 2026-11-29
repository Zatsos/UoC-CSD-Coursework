import java.security.MessageDigest;

public class VulnerableMD5 {
    public static void main(String[] args) throws Exception {
        String data = "SensitiveData";
        MessageDigest md = MessageDigest.getInstance("MD5");
        byte[] digest = md.digest(data.getBytes());

        System.out.print("MD5 hash: ");
        for (byte b : digest) {
            System.out.printf("%02x", b);
        }
        System.out.println();
    }
}