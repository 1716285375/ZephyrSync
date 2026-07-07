using System;
using System.Net;
using System.Net.Sockets;

namespace ZephyrSync.Transport
{
    public class UdpTransport : IDisposable
    {
        private readonly Socket _socket;
        private readonly EndPoint _recvEndPoint;
        private bool _disposed;

        public UdpTransport()
        {
            _socket = new Socket(AddressFamily.InterNetwork, SocketType.Dgram, ProtocolType.Udp);
            _socket.Blocking = false;
            _recvEndPoint = new IPEndPoint(IPAddress.Any, 0);
        }

        public void Bind(int port)
        {
            _socket.Bind(new IPEndPoint(IPAddress.Any, port));
        }

        public int SendTo(byte[] data, int length, string host, int port)
        {
            var ep = new IPEndPoint(IPAddress.Parse(host), port);
            try
            {
                return _socket.SendTo(data, 0, length, SocketFlags.None, ep);
            }
            catch (SocketException ex) when (ex.SocketErrorCode == SocketError.WouldBlock)
            {
                return 0;
            }
        }

        public int ReceiveFrom(byte[] buffer, out string sourceHost, out int sourcePort)
        {
            sourceHost = "";
            sourcePort = 0;
            try
            {
                EndPoint ep = new IPEndPoint(IPAddress.Any, 0);
                int received = _socket.ReceiveFrom(buffer, 0, buffer.Length, SocketFlags.None, ref ep);
                if (received > 0 && ep is IPEndPoint ipEp)
                {
                    sourceHost = ipEp.Address.ToString();
                    sourcePort = ipEp.Port;
                }
                return received;
            }
            catch (SocketException ex) when (ex.SocketErrorCode == SocketError.WouldBlock)
            {
                return 0;
            }
        }

        public bool Poll(int timeoutMicroseconds)
        {
            return _socket.Poll(timeoutMicroseconds, SelectMode.SelectRead);
        }

        public void Dispose()
        {
            if (!_disposed)
            {
                _socket.Close();
                _disposed = true;
            }
        }
    }
}
