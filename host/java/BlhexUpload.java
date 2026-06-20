// SPDX-License-Identifier: Apache-2.0
// Copyright (c) 2026 zoubata <zoubata@yahoo.fr>
//
// blhex uploader (host, Java) — mirrors host/python/blhex_upload.py and host/c.
// Speaks our Intel-HEX + extension-record protocol. java.util.zip.CRC32 == CRC-32/IEEE,
// matching the firmware's crc32_ieee. Serial upload needs jSerialComm (TODO);
// --selftest and --dry-run work with plain Java.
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

    static int selftest() {
        CRC32 c = new CRC32(); c.update("123456789".getBytes());
        if (c.getValue() != 0xCBF43926L) return 1;
        if (!ihexLine(0x01, 0, null).equals(":00000001FF")) return 1;
        System.out.println("java selftest: OK (crc32, ihex checksum, EOF)");
        return 0;
    }

    public static void main(String[] a) throws Exception {
        String image = null; long addr = 0x2000; boolean go = false, dry = false, self = false;
        for (int i = 0; i < a.length; i++) {
            switch (a[i]) {
                case "--selftest" -> self = true;
                case "--dry-run"  -> dry = true;
                case "--go"       -> go = true;
                case "--addr"     -> addr = Long.decode(a[++i]);
                case "--port"     -> i++;   // serial TODO (jSerialComm)
                default           -> image = a[i];
            }
        }
        if (self) System.exit(selftest());
        if (image == null) {
            System.err.println("usage: BlhexUpload [--selftest] img --addr A [--go] [--dry-run]");
            System.exit(2);
        }
        byte[] data = java.nio.file.Files.readAllBytes(java.nio.file.Path.of(image));
        for (String ln : emitImage(data, addr, go)) System.out.println(ln);
        if (!dry) System.err.println("# serial upload needs jSerialComm (TODO); printed lines");
    }
}
