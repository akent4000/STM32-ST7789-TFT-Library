using System.Drawing;
using System.IO;
using St7789Monitor;

class Packet {
    static void Main() {
        var packet = WireFormat.Encode(Color.Red, new[] {
            Reading.FromPercent(23), Reading.FromPercent(47), Reading.FromPercent(95),
            new Reading("5 MB/s"), new Reading("0 B/s"), new Reading("12:34:56")
        });
        File.WriteAllText("build/packet.txt", packet);
        // Keep a valid CRC so only the layout check can reject the packet.
        var body = packet.Substring(1, 89).ToCharArray();
        body[5] = '1';
        body[19] = '0';
        int crc = 65535;
        foreach (char c in body) {
            crc ^= c << 8;
            for (int bit = 0; bit < 8; ++bit)
                crc = ((crc << 1) ^ ((crc & 32768) != 0 ? 0x1021 : 0)) & 65535;
        }
        File.WriteAllText("build/swapped.txt", "@" + new string(body) + crc.ToString("X4") + "\n");
    }
}
