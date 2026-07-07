using System.Runtime.InteropServices;

namespace ZephyrSync.Protocol
{
    [StructLayout(LayoutKind.Sequential, Pack = 1)]
    public struct PacketHeader
    {
        public ushort magic;
        public byte protocolVersion;
        public byte packetFlags;
        public uint sessionId;
        public ushort packetSequence;
        public ushort ackSequence;
        public uint ackBits;
        public uint senderTick;
        public ushort payloadBytes;

        public void Reset()
        {
            magic = ProtocolConstants.Magic;
            protocolVersion = ProtocolConstants.Version;
            packetFlags = 0;
            sessionId = 0;
            packetSequence = 0;
            ackSequence = 0;
            ackBits = 0;
            senderTick = 0;
            payloadBytes = 0;
        }
    }

    public struct MessageFrame
    {
        public byte messageType;
        public byte channel;
        public byte messageFlags;
        public byte reserved;
        public ushort messageSequence;
        public ushort bodyBytes;
    }
}
