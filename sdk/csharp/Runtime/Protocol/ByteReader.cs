using System;

namespace ZephyrSync.Protocol
{
    public class ByteReader
    {
        private readonly byte[] _buffer;
        private int _position;
        private readonly int _length;

        public ByteReader(byte[] buffer, int offset, int length)
        {
            _buffer = buffer;
            _position = offset;
            _length = offset + length;
        }

        public int Position => _position;
        public int Remaining => _length - _position;

        public byte ReadU8()
        {
            return _buffer[_position++];
        }

        public ushort ReadU16()
        {
            ushort v = (ushort)(_buffer[_position] | (_buffer[_position + 1] << 8));
            _position += 2;
            return v;
        }

        public uint ReadU32()
        {
            uint v = (uint)(_buffer[_position]
                          | (_buffer[_position + 1] << 8)
                          | (_buffer[_position + 2] << 16)
                          | (_buffer[_position + 3] << 24));
            _position += 4;
            return v;
        }

        public float ReadFloat()
        {
            uint bits = ReadU32();
            return BitConverter.ToSingle(BitConverter.GetBytes(bits), 0);
        }

        public void ReadBytes(byte[] dest, int offset, int count)
        {
            Buffer.BlockCopy(_buffer, _position, dest, offset, count);
            _position += count;
        }

        public PacketHeader ReadHeader()
        {
            PacketHeader h = new PacketHeader();
            h.magic = ReadU16();
            h.protocolVersion = ReadU8();
            h.packetFlags = ReadU8();
            h.sessionId = ReadU32();
            h.packetSequence = ReadU16();
            h.ackSequence = ReadU16();
            h.ackBits = ReadU32();
            h.senderTick = ReadU32();
            h.payloadBytes = ReadU16();
            return h;
        }

        public MessageFrame ReadFrame()
        {
            MessageFrame f = new MessageFrame();
            f.messageType = ReadU8();
            f.channel = ReadU8();
            f.messageFlags = ReadU8();
            f.reserved = ReadU8();
            f.messageSequence = ReadU16();
            f.bodyBytes = ReadU16();
            return f;
        }

        public void Skip(int bytes)
        {
            _position += bytes;
        }
    }
}
