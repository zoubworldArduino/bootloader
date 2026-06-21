// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
//
// blhex uploader (host, Java) — mirrors host/python/blhex_upload.py and host/c.
// Speaks our Intel-HEX + extension-record protocol. java.util.zip.CRC32 == CRC-32/IEEE,
// matching the firmware's crc32_ieee.
//
// --selftest and --dry-run need only the JDK. Real serial upload uses jSerialComm
// (com.fazecast.jSerialComm.SerialPort), reached purely by reflection so this file
// compiles and `make host-java` stays green WITHOUT the jar. To send for real, put
// jSerialComm.jar on the classpath:
//   java -cp build/host/java:jSerialComm.jar BlhexUpload app.bin --addr 0x2000 \
//        --port /dev/ttyUSB0 --baud 115200 --go
// No --port, or a missing jar, falls back to printing the lines.
import java.lang.reflect.Method;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;
import java.util.zip.CRC32;

public class BlhexUpload {

    static String ihexLine(int type, int addr, byte[] data) {
        int len = (data == null) ? 0 : data.length;
        int sum = len + ((addr >> 8) & 0xFF) + (addr & 0xFF) + type;
        StringBuilder sb = new StringBuilder(String.format(":%02X%04X%02X", len, addr & 0xFFFF, type));
        if (data != null) for (byte b : data) { sb.append(String.format("%02X", b & 0xFF)); sum += b & 0xFF; }
        sb.append(String.format("%02X", (-sum) & 0xFF));
        return sb.toString();
    }

    static byte[] be32(long v) {
        return new byte[]{ (byte)(v >> 24), (byte)(v >> 16), (byte)(v >> 8), (byte)v };
    }

    static List<String> emitImage(byte[] data, long base, boolean go) {
        List<String> out = new ArrayList<>();
        out.add(ihexLine(0xA0, 0, null));                         // IDENTIFY
        byte[] er = new byte[8];
        System.arraycopy(be32(base), 0, er, 0, 4);
        System.arraycopy(be32(data.length), 0, er, 4, 4);
        out.add(ihexLine(0xA1, 0, er));                           // ERASE
        long curUpper = -1;
        for (int off = 0; off < data.length; ) {
            long addr = base + off;
            int upper = (int)((addr >> 16) & 0xFFFF);
            if (upper != curUpper) {
                out.add(ihexLine(0x04, 0, new byte[]{ (byte)(upper >> 8), (byte)upper }));
                curUpper = upper;
            }
            int n = Math.min(16, data.length - off);
            out.add(ihexLine(0x00, (int)(addr & 0xFFFF), Arrays.copyOfRange(data, off, off + n)));
            off += n;
        }
        CRC32 c = new CRC32(); c.update(data);
        out.add(ihexLine(0xA2, 0, be32(c.getValue())));           // IMAGE_CRC
        out.add(ihexLine(0x01, 0, null));                         // EOF
        if (go) out.add(ihexLine(0xA3, 0, be32(base)));           // GO
        return out;
    }

    /**
     * Send the blhex lines over a real port using jSerialComm, loaded reflectively
     * so this class never hard-depends on the jar. Returns false if jSerialComm is
     * not on the classpath (caller then falls back to printing).
     */
    static boolean sendSerial(String port, int baud, List<String> lines) throws Exception {
        Class<?> sp;
        try {
            sp = Class.forName("com.fazecast.jSerialComm.SerialPort");
        } catch (ClassNotFoundException e) {
            System.err.println("# jSerialComm not on classpath; add jSerialComm.jar to -cp for real serial");
            return false;
        }
        Object p = sp.getMethod("getCommPort", String.class).invoke(null, port);
        sp.getMethod("setBaudRate", int.class).invoke(p, baud);
        sp.getMethod("setComPortParameters", int.class, int.class, int.class, int.class)
          .invoke(p, baud, 8, 1 /*ONE_STOP_BIT*/, 0 /*NO_PARITY*/);
        // BLOCKING read/write with a 2 s read timeout.
        sp.getMethod("setComPortTimeouts", int.class, int.class, int.class)
          .invoke(p, 0x11 /*TIMEOUT_READ_BLOCKING|TIMEOUT_WRITE_BLOCKING*/, 2000, 2000);
        if (!(Boolean) sp.getMethod("openPort").invoke(p)) {
            System.err.println("open port failed: " + port);
            System.exit(1);
        }
        Method write = sp.getMethod("writeBytes", byte[].class, long.class);
        Method read  = sp.getMethod("readBytes", byte[].class, long.class);
        try {
            for (String ln : lines) {
                byte[] tx = (ln + "\n").getBytes();
                write.invoke(p, tx, (long) tx.length);
                byte[] rx = new byte[128];
                int k = (Integer) read.invoke(p, rx, (long) rx.length);
                String resp = (k > 0) ? new String(rx, 0, k).trim() : "";
                System.out.printf("%-20s -> %s%n", ln.length() > 20 ? ln.substring(0, 20) : ln, resp);
                if (resp.startsWith("!")) { System.err.println("NAK from device"); System.exit(1); }
            }
        } finally {
            sp.getMethod("closePort").invoke(p);
        }
        return true;
    }

    static int selftest() {
        CRC32 c = new CRC32(); c.update("123456789".getBytes());
        if (c.getValue() != 0xCBF43926L) return 1;
        if (!ihexLine(0x01, 0, null).equals(":00000001FF")) return 1;
        System.out.println("java selftest: OK (crc32, ihex checksum, EOF)");
        return 0;
    }

    public static void main(String[] a) throws Exception {
        String image = null, port = null; long addr = 0x2000; int baud = 115200;
        boolean go = false, dry = false, self = false;
        for (int i = 0; i < a.length; i++) {
            switch (a[i]) {
                case "--selftest" -> self = true;
                case "--dry-run"  -> dry = true;
                case "--go"       -> go = true;
                case "--addr"     -> addr = Long.decode(a[++i]);
                case "--baud"     -> baud = Integer.decode(a[++i]);
                case "--port"     -> port = a[++i];
                default           -> image = a[i];
            }
        }
        if (self) System.exit(selftest());
        if (image == null) {
            System.err.println("usage: BlhexUpload [--selftest] img --addr A [--go] [--port P [--baud B]|--dry-run]");
            System.exit(2);
        }
        byte[] data = java.nio.file.Files.readAllBytes(java.nio.file.Path.of(image));
        List<String> lines = emitImage(data, addr, go);

        if (dry || port == null) {                 // no hardware: print the frame
            for (String ln : lines) System.out.println(ln);
            if (port == null) System.err.println("# (no --port: dry run)");
            return;
        }
        if (!sendSerial(port, baud, lines)) {      // jar absent: fall back to print
            for (String ln : lines) System.out.println(ln);
        }
    }
}
