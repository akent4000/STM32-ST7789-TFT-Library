using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Drawing;
using System.Globalization;
using System.IO;
using System.Net.NetworkInformation;
using System.Runtime.InteropServices;
using System.Text;

namespace St7789Monitor
{
    internal static class Metrics
    {
        internal static readonly string[] DisplayNames = { "CPU", "RAM", "Disk", "Net RX", "Net TX", "Time" };
        internal static readonly string[] SettingsNames = {
            "Загрузка процессора", "Использование памяти", "Заполнение системного диска",
            "Сеть · приём", "Сеть · отправка", "Время на ПК"
        };
    }

    internal sealed class Reading
    {
        internal readonly string Value;
        internal readonly int? Percent;

        internal Reading(string value, int? percent = null)
        {
            Value = value;
            Percent = percent;
        }

        internal static Reading FromPercent(double value)
        {
            int percent = (int)Math.Round(Math.Max(0, Math.Min(100, value)));
            return new Reading(percent.ToString(CultureInfo.InvariantCulture) + "%", percent);
        }
    }

    internal sealed class SystemSampler
    {
        [DllImport("kernel32.dll")]
        [return: MarshalAs(UnmanagedType.Bool)]
        private static extern bool GetSystemTimes(out ulong idle, out ulong kernel, out ulong user);

        [DllImport("kernel32.dll")]
        [return: MarshalAs(UnmanagedType.Bool)]
        private static extern bool GlobalMemoryStatusEx(ref MemoryStatus status);

        [StructLayout(LayoutKind.Sequential)]
        private struct MemoryStatus
        {
            internal uint Length, Load;
            internal ulong TotalPhysical, AvailablePhysical, TotalPageFile, AvailablePageFile;
            internal ulong TotalVirtual, AvailableVirtual, AvailableExtendedVirtual;
        }

        private struct Traffic
        {
            internal long Received, Sent;
        }

        private static readonly Reading Unavailable = new Reading("--");
        private static readonly string[] RateUnits = { "B/s", "KB/s", "MB/s", "GB/s", "TB/s" };
        private readonly DriveInfo systemDrive = new DriveInfo(Path.GetPathRoot(Environment.SystemDirectory));
        private readonly Stopwatch clock = Stopwatch.StartNew();
        private ulong lastIdle, lastTotal;
        private Dictionary<string, Traffic> lastTraffic;
        private double lastTrafficTime;

        internal Reading[] Sample()
        {
            double? receiveRate, sendRate;
            ReadNetwork(out receiveRate, out sendRate);
            return new[] {
                ReadCpu(), ReadMemory(), ReadDisk(), FormatRate(receiveRate), FormatRate(sendRate),
                new Reading(DateTime.Now.ToString("HH:mm:ss", CultureInfo.InvariantCulture))
            };
        }

        private Reading ReadCpu()
        {
            ulong idle, kernel, user;
            if (!GetSystemTimes(out idle, out kernel, out user)) {
                lastTotal = 0;
                return Unavailable;
            }
            ulong total = kernel + user;
            Reading reading = Unavailable;
            if (lastTotal != 0 && total > lastTotal && idle >= lastIdle) {
                reading = Reading.FromPercent(100.0 * (1.0 - (double)(idle - lastIdle) / (total - lastTotal)));
            }
            lastIdle = idle;
            lastTotal = total;
            return reading;
        }

        private static Reading ReadMemory()
        {
            var status = new MemoryStatus { Length = (uint)Marshal.SizeOf(typeof(MemoryStatus)) };
            return GlobalMemoryStatusEx(ref status) ? Reading.FromPercent(status.Load) : Unavailable;
        }

        private Reading ReadDisk()
        {
            try {
                long size = systemDrive.TotalSize;
                return size > 0 ? Reading.FromPercent(100.0 * (1.0 - (double)systemDrive.TotalFreeSpace / size))
                                : Unavailable;
            } catch (IOException) {
                return Unavailable;
            } catch (UnauthorizedAccessException) {
                return Unavailable;
            }
        }

        private void ReadNetwork(out double? receiveRate, out double? sendRate)
        {
            var traffic = new Dictionary<string, Traffic>();
            receiveRate = sendRate = null;
            try {
                foreach (var adapter in NetworkInterface.GetAllNetworkInterfaces()) {
                    if (adapter.OperationalStatus != OperationalStatus.Up ||
                        adapter.NetworkInterfaceType == NetworkInterfaceType.Loopback ||
                        adapter.NetworkInterfaceType == NetworkInterfaceType.Tunnel) {
                        continue;
                    }
                    try {
                        var counts = adapter.GetIPStatistics();
                        traffic[adapter.Id] = new Traffic { Received = counts.BytesReceived, Sent = counts.BytesSent };
                    } catch (NetworkInformationException) {
                        // An adapter can disappear while Windows is enumerating it.
                    }
                }
            } catch (NetworkInformationException) {
                lastTraffic = null;
                return;
            }

            double now = clock.Elapsed.TotalSeconds;
            double elapsed = now - lastTrafficTime;
            if (lastTraffic != null && elapsed > 0) {
                double received = 0, sent = 0;
                foreach (var adapter in traffic) {
                    Traffic previous;
                    if (lastTraffic.TryGetValue(adapter.Key, out previous)) {
                        received += Math.Max(0, adapter.Value.Received - previous.Received);
                        sent += Math.Max(0, adapter.Value.Sent - previous.Sent);
                    }
                }
                receiveRate = received / elapsed;
                sendRate = sent / elapsed;
            }
            lastTraffic = traffic;
            lastTrafficTime = now;
        }

        private static Reading FormatRate(double? rate)
        {
            if (!rate.HasValue) {
                return Unavailable;
            }
            double value = rate.Value;
            int unit = 0;
            while (value >= 1000 && unit < RateUnits.Length - 1) {
                value /= 1000;
                ++unit;
            }
            var number = value.ToString(unit == 0 || value >= 100 ? "0" : "0.0", CultureInfo.InvariantCulture);
            return new Reading(number + " " + RateUnits[unit]);
        }
    }

    internal static class WireFormat
    {
        internal const int Baud = 38400;
        internal const int ValueWidth = 10;
        internal const char Ack = '\x06';

        internal static ushort Rgb565(Color color)
        {
            return (ushort)(((color.R >> 3) << 11) | ((color.G >> 2) << 5) | (color.B >> 3));
        }

        internal static Color DisplayColor(int rgb565)
        {
            return Color.FromArgb((rgb565 >> 11) * 255 / 31, ((rgb565 >> 5) & 63) * 255 / 63, (rgb565 & 31) * 255 / 31);
        }

        internal static string Encode(Color accent, IEnumerable<int> order, Reading[] readings)
        {
            var payload = new StringBuilder("1");
            payload.Append(Rgb565(accent).ToString("X4", CultureInfo.InvariantCulture));
            foreach (int metric in order) {
                Reading reading = readings[metric];
                payload.Append((char)('0' + metric));
                payload.Append(reading.Percent.HasValue
                    ? reading.Percent.Value.ToString("D3", CultureInfo.InvariantCulture) : "---");
                payload.Append(reading.Value.PadLeft(ValueWidth));
            }

            ushort crc = 0xffff;
            foreach (char character in payload.ToString()) {
                crc ^= (ushort)(character << 8);
                for (int bit = 0; bit < 8; ++bit) {
                    crc = (ushort)((crc << 1) ^ ((crc & 0x8000) != 0 ? 0x1021 : 0));
                }
            }
            return "@" + payload + crc.ToString("X4", CultureInfo.InvariantCulture) + "\n";
        }
    }
}
