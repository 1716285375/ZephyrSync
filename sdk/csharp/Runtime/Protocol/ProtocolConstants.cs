namespace ZephyrSync.Protocol
{
    public static class ProtocolConstants
    {
        public const ushort Magic = 0x5A53;
        public const byte Version = 1;
        public const int PacketHeaderSize = 22;
        public const int MessageFrameHeaderSize = 8;
        public const int MaxDatagramBytes = 1200;
        public const int MaxPayloadBytes = MaxDatagramBytes - PacketHeaderSize;
    }

    public enum MessageType : byte
    {
        ConnectRequest   = 1,
        ConnectChallenge = 2,
        ConnectConfirm   = 3,
        ConnectAccept    = 4,
        Disconnect       = 5,
        KeepAlive        = 6,
        Ping             = 7,
        Pong             = 8,
        InputBundle      = 9,
        Snapshot         = 10,
        SnapshotAck      = 11,
        FireCommand      = 12,
        ServerEvent      = 13,
    }
}
