package com.ime8814.android;

import java.io.*;
import java.nio.charset.StandardCharsets;
import java.security.*;
import java.util.*;
import java.util.regex.*;

/** Extract only immutable, APK-pinned model files. This class never receives editor data. */
final class Aid25Assets {
    private Aid25Assets() {}
    interface Source { InputStream open(String name) throws IOException; }
    private static final Pattern ROW = Pattern.compile("([a-f0-9]{64})  ((?:host|model)/[a-zA-Z0-9_./-]+)");
    private static final long LIMIT = 512L << 20;
    private static String hex(byte[] bytes) {
        StringBuilder s = new StringBuilder();
        for (byte b : bytes) s.append(Character.forDigit((b & 255) >>> 4, 16)).append(Character.forDigit(b & 15, 16));
        return s.toString();
    }
    private static File directory(File root) throws IOException {
        if ((!root.isDirectory() && !root.mkdirs()) || !root.equals(root.getCanonicalFile()))
            throw new IOException("Invalid resource directory");
        return root;
    }
    private static String stream(InputStream in, OutputStream out, byte[] buf) throws IOException, GeneralSecurityException {
        MessageDigest md = MessageDigest.getInstance("SHA-256");
        long size = 0;
        for (int n; (n = in.read(buf)) != -1;) {
            if ((size += n) > LIMIT) throw new IOException("Resource too large");
            md.update(buf, 0, n);
            if (out != null) out.write(buf, 0, n);
        }
        if (size == 0) throw new IOException("Empty resource");
        return hex(md.digest());
    }
    static synchronized File verify(Source assets, File privateRoot) throws IOException, GeneralSecurityException {
        Map<String,String> specs = new LinkedHashMap<>();
        MessageDigest id = MessageDigest.getInstance("SHA-256");
        boolean host = false, model = false;
        try (BufferedReader reader = new BufferedReader(new InputStreamReader(
                assets.open("integrity.sha256"), StandardCharsets.US_ASCII))) {
            for (String line; (line = reader.readLine()) != null;) {
                Matcher entry = ROW.matcher(line);
                if (specs.size() >= 1024 || !entry.matches() || line.length() > 384)
                    throw new IOException("Invalid model manifest");
                String name = entry.group(2);
                for (String part : name.split("/", -1))
                    if (part.isEmpty() || part.startsWith(".")) throw new IOException("Invalid filename");
                if (specs.put(name, entry.group(1)) != null) throw new IOException("Duplicate resource");
                host |= name.startsWith("host/");
                model |= name.startsWith("model/");
                id.update(line.getBytes(StandardCharsets.US_ASCII));
                id.update((byte)10);
            }
        }
        if (!host || !model) throw new IOException("Incomplete model manifest");
        File root = directory(new File(privateRoot.getCanonicalFile(), "aid25-" + hex(id.digest())));
        byte[] buf = new byte[64 * 1024];
        for (Map.Entry<String,String> entry : specs.entrySet()) {
            File target = new File(root, entry.getKey());
            if (!target.equals(target.getCanonicalFile())) throw new IOException("Resource path changed");
            File parent = directory(target.getParentFile());
            if (target.isFile() && target.length() > 0 && target.length() <= LIMIT) {
                try (InputStream cached = new FileInputStream(target)) {
                    if (entry.getValue().equals(stream(cached, null, buf))) continue;
                }
            }
            File temp = File.createTempFile("aid25-", ".part", parent);
            try {
                try (InputStream in = assets.open(entry.getKey()); FileOutputStream out = new FileOutputStream(temp)) {
                    if (!entry.getValue().equals(stream(in, out, buf))) throw new IOException("Model digest mismatch");
                    out.getFD().sync();
                }
                // Android can replace a regular file atomically. Some filesystems refuse
                // this, so fall back only for the corrupt cache entry we just checked.
                if (!temp.renameTo(target) && !(target.isFile() && target.delete() && temp.renameTo(target)))
                    throw new IOException("Model install failed");
            } finally {
                if (temp.exists()) temp.delete();
            }
        }
        return root;
    }
}
