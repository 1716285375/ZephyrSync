using System;

namespace ZephyrSync.Protocol
{
    public class ByteWriter
    {
        private readonly byte[] _buffer;
        private int _position;

        public ByteWriter(byte[] buffer)
        {
            _buffer = buffer;
            _position = 0;
        }

        public int Position => _position;
        public int Written => _position;
        public int Remaining => _buffer.Length - _position;
        public ArraySegment<byte> Data => new ArraySegment<byte>(_buffer, 0, _position);

        public void WriteU8(byte value)
        {
            _buffer[_position++] = value;
        }

        public void WriteU16(ushort value)
        {
            _buffer[_position]     = (byte)(value & 0xFF);
            _buffer[_position + 1] = (byte)((value >> 8) & 0xFF);
            _position += 2;
        }

        public void WriteU32(uint value)
        {
            _buffer[_position]     = (byte)(value & 0xFF);
            _buffer[_position + 1] = (byte)((value >> 8) & 0xFF);
            _buffer[_position + 2] = (byte)((value >> 16) & 0xFF);
            _buffer[_position + 3] = (byte)((value >> 24) & 0xFF);
            _position += 4;
        }

        public void WriteBytes(byte[] data, int offset, int length)
        {
            Buffer.BlockCopy(data, offset, _buffer, _position, length);
            _position += length;
        }

        public void WriteHeader(PacketHeader header)
        {
            WriteU16(header.magic);
            WriteU8(header.protocolVersion);
            WriteU8(header.packetFlags);
            WriteU32(header.sessionId);
            WriteU16(header.packetSequence);
            WriteU16(header.ackSequence);
            WriteU32(header.ackBits);
            WriteU32(header.senderTick);
            WriteU16(header.payloadBytes);
        }

        public void WriteFrame(MessageFrame frame)
        {
            WriteU8(frame.messageType);
            WriteU8(frame.channel);
            WriteU8(frame.messageFlags);
            WriteU8(frame.reserved);
            WriteU16(frame.messageSequence);
            WriteU16(frame.bodyBytes);
        }
    }
}
