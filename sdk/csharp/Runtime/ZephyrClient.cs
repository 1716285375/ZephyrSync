using System;
using System.Collections.Generic;
using ZephyrSync.Protocol;
using ZephyrSync.Transport;

namespace ZephyrSync
{
    public class ZephyrClient : IDisposable
    {
        private readonly UdpTransport _transport;
        private readonly string _serverHost;
        private readonly int _serverPort;
        private readonly byte[] _recvBuffer;

        private ushort _sendSequence;
        private ushort _inputSequence;
        private uint _clientTick;
        private ushort _lastReceivedSeq;
        private uint _ackBits;

        public uint SessionId { get; private set; }
        public uint PlayerEntity { get; private set; }
        public bool Connected { get; private set; }

        private readonly Dictionary<ushort, SnapshotData> _snapshotHistory = new();

        public SnapshotData? LatestSnapshot { get; private set; }
        public float LocalPosX { get; private set; }
        public float LocalPosY { get; private set; }

        public event Action<uint, uint> OnConnected;
        public event Action<SnapshotData> OnSnapshot;

        public ZephyrClient(string serverHost = "127.0.0.1", int serverPort = 27020)
        {
            _serverHost = serverHost;
            _serverPort = serverPort;
            _transport = new UdpTransport();
            _transport.Bind(0);
            _recvBuffer = new byte[ProtocolConstants.MaxDatagramBytes];
        }

        public void Connect()
        {
            var packet = PacketCodec.BuildConnectRequest(_sendSequence++);
            _transport.SendTo(packet, packet.Length, _serverHost, _serverPort);
        }

        public void SendInput(sbyte moveX, sbyte moveY, ushort aimAngle = 0, ushort buttons = 0)
        {
            if (!Connected) return;

            var packet = PacketCodec.BuildInputBundle(
                SessionId, _sendSequence++, _lastReceivedSeq, _ackBits,
                _clientTick, moveX, moveY, aimAngle,
                _inputSequence++, buttons);

            _transport.SendTo(packet, packet.Length, _serverHost, _serverPort);
            _clientTick++;
        }

        public void Poll()
        {
            while (_transport.Poll(0))
            {
                int received = _transport.ReceiveFrom(_recvBuffer, out _, out _);
                if (received <= 0) continue;

                ProcessPacket(received);
            }
        }

        private void ProcessPacket(int length)
        {
            var reader = new ByteReader(_recvBuffer, 0, length);
            if (reader.Remaining < ProtocolConstants.PacketHeaderSize) return;

            var header = reader.ReadHeader();
            if (header.magic != ProtocolConstants.Magic) return;
            if (header.protocolVersion != ProtocolConstants.Version) return;

            RecordAck(header.packetSequence);

            int payloadEnd = reader.Position + header.payloadBytes;
            while (reader.Position < payloadEnd)
            {
                if (reader.Remaining < ProtocolConstants.MessageFrameHeaderSize) break;

                var frame = reader.ReadFrame();
                if (frame.bodyBytes > (payloadEnd - reader.Position)) break;

                int bodyStart = reader.Position;
                var msgType = (MessageType)frame.messageType;

                if (msgType == MessageType.ConnectAccept && frame.bodyBytes >= 8)
                {
                    SessionId = reader.ReadU32();
                    PlayerEntity = reader.ReadU32();
                    Connected = true;
                    OnConnected?.Invoke(SessionId, PlayerEntity);
                }
                else if (msgType == MessageType.Snapshot)
                {
                    if (reader.Remaining < 4) break;
                    var snap = new SnapshotData();
                    snap.snapshotId = reader.ReadU16();
                    snap.baselineId = reader.ReadU16();

                    bool decoded = false;
                    if (snap.baselineId == 0xFFFF)
                    {
                        decoded = PacketCodec.TryDecodeFullSnapshot(reader, ref snap);
                    }
                    else if (_snapshotHistory.TryGetValue(snap.baselineId, out var baseline))
                    {
                        decoded = PacketCodec.TryDecodeDeltaSnapshot(reader, ref snap, baseline);
                    }

                    if (decoded)
                    {
                        _snapshotHistory[snap.snapshotId] = snap;
                        LatestSnapshot = snap;
                        OnSnapshot?.Invoke(snap);

                        foreach (var e in snap.entities)
                        {
                            if (e.entityId == PlayerEntity)
                            {
                                LocalPosX = e.positionX;
                                LocalPosY = e.positionY;
                            }
                        }
                    }
                }

                int advanced = reader.Position - bodyStart;
                if (advanced < frame.bodyBytes)
                    reader.Skip(frame.bodyBytes - advanced);
            }
        }

        private void RecordAck(ushort sequence)
        {
            if (_lastReceivedSeq == 0 && _ackBits == 0)
            {
                _lastReceivedSeq = sequence;
                return;
            }

            int diff = sequence - _lastReceivedSeq;
            if (diff > 0 && diff <= 32)
            {
                _ackBits <<= diff;
                _lastReceivedSeq = sequence;
            }
            else if (diff < 0 && -diff <= 32)
            {
                _ackBits |= (uint)(1 << (-diff - 1));
            }
        }

        public void Dispose()
        {
            _transport?.Dispose();
        }
    }
}
