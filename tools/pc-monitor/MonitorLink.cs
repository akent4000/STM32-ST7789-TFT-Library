using System;
using System.Diagnostics;
using System.IO;
using System.IO.Ports;
using System.Net;
using System.Net.Sockets;
using System.Text;
using System.Threading;

namespace St7789Monitor
{
    internal interface IMonitorLink : IDisposable
    {
        bool ReadAck();
        void Send(string packet);
    }

    internal sealed class SerialMonitorLink : IMonitorLink
    {
        private readonly SerialPort port;

        internal SerialMonitorLink(string name)
        {
            port = new SerialPort(name, WireFormat.Baud, Parity.None, 8, StopBits.One) { WriteTimeout = 250 };
            try {
                port.Open();
            } catch {
                port.Dispose();
                throw;
            }
        }

        public bool ReadAck() { return port.ReadExisting().IndexOf(WireFormat.Ack) >= 0; }
        public void Send(string packet) { port.Write(packet); }
        public void Dispose() { port.Dispose(); }
    }

    internal sealed class SwdMonitorLink : IMonitorLink
    {
        private readonly Process server;
        private readonly TcpClient client;
        private readonly NetworkStream stream;
        private readonly byte[] received = new byte[128];

        private SwdMonitorLink(Process server, TcpClient client)
        {
            this.server = server;
            this.client = client;
            stream = client.GetStream();
            stream.WriteTimeout = 250;
        }

        private static string FindOpenOcd()
        {
            string configured = Environment.GetEnvironmentVariable("OPENOCD_EXE");
            if (File.Exists(configured)) return Path.GetFullPath(configured);
            foreach (string entry in (Environment.GetEnvironmentVariable("PATH") ?? "").Split(Path.PathSeparator)) {
                if (string.IsNullOrWhiteSpace(entry)) continue;
                string candidate = Path.Combine(entry.Trim('"'), "openocd.exe");
                if (File.Exists(candidate)) return Path.GetFullPath(candidate);
            }
            string msys = Path.Combine(Path.GetPathRoot(Environment.SystemDirectory), @"msys64\ucrt64\bin\openocd.exe");
            if (File.Exists(msys)) return msys;
            throw new FileNotFoundException("Укажите путь к OpenOCD в PATH или OPENOCD_EXE.");
        }

        internal static SwdMonitorLink Open()
        {
            string exe = FindOpenOcd();
            var reservation = new TcpListener(IPAddress.Loopback, 0);
            reservation.Start();
            int port = ((IPEndPoint)reservation.LocalEndpoint).Port;
            reservation.Stop();

            var start = new ProcessStartInfo(exe,
                "-f interface/stlink-dap.cfg -c \"transport select dapdirect_swd\" -f target/stm32f1x.cfg " +
                "-c \"reset_config none; adapter speed 240; bindto 127.0.0.1; gdb_port disabled; " +
                "tcl_port disabled; telnet_port disabled; init; rtt setup 0x20000000 0x1000 {SEGGER RTT}; rtt start; " +
                "rtt server start " + port + " 0\"") {
                UseShellExecute = false, CreateNoWindow = true, RedirectStandardError = true
            };
            var server = new Process { StartInfo = start };
            string errorText = null;
            server.ErrorDataReceived += delegate(object sender, DataReceivedEventArgs args) {
                if (args.Data != null && args.Data.StartsWith("Error:", StringComparison.Ordinal)) {
                    errorText = args.Data;
                }
            };

            bool started = false;
            try {
                started = server.Start();
                if (!started) throw new IOException("Не удалось запустить OpenOCD.");
                server.BeginErrorReadLine();
                Stopwatch elapsed = Stopwatch.StartNew();
                while (elapsed.ElapsedMilliseconds < 5000 && !server.HasExited) {
                    var client = new TcpClient { NoDelay = true };
                    try {
                        client.Connect(IPAddress.Loopback, port);
                        return new SwdMonitorLink(server, client);
                    } catch (SocketException) {
                        client.Close();
                        Thread.Sleep(100);
                    }
                }
                if (server.HasExited) server.WaitForExit();
                throw new IOException(errorText ?? "OpenOCD не открыл канал RTT. Проверьте ST-LINK и прошивку Monitor.");
            } catch {
                if (started) StopServer(server);
                else server.Dispose();
                throw;
            }
        }

        public bool ReadAck()
        {
            if (server.HasExited) throw new IOException("OpenOCD завершил работу.");
            bool acknowledged = false;
            while (stream.DataAvailable) {
                int count = stream.Read(received, 0, received.Length);
                acknowledged = acknowledged || Array.IndexOf(received, (byte)WireFormat.Ack, 0, count) >= 0;
            }
            return acknowledged;
        }

        public void Send(string packet)
        {
            byte[] bytes = Encoding.ASCII.GetBytes(packet);
            stream.Write(bytes, 0, bytes.Length);
        }

        public void Dispose()
        {
            client.Close();
            StopServer(server);
        }

        private static void StopServer(Process server)
        {
            try {
                if (!server.HasExited) server.Kill();
                server.WaitForExit(1000);
            } catch (InvalidOperationException) {
                // The server may exit when the connection closes.
            } finally {
                server.Dispose();
            }
        }
    }
}
