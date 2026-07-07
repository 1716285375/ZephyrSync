using System;
using System.Collections.Generic;

namespace ZephyrSync.Protocol
{
    public static class PacketCodec
    {
        // Quantization (matching C++ exactly)
        private const float kPosMin = -1024f, kPosMax = 1023.96875f, kPosPrec = 1f / 32f;
        private const float kVelMin = -64f, kVelMax = 63.984375f, kVelPrec = 1f / 64f;

        private static short QuantizePosition(float v) =>
            (short)Math.Round(Math.Clamp(v, kPosMin, kPosMax) * 32f);
        private static float DequantizePosition(short v) => v / 32f;
        private static short QuantizeVelocity(float v) =>
            (short)Math.Round(Math.Clamp(v, kVelMin, kVelMax) * 64f);
        private static float DequantizeVelocity(short v) => v / 64f;
        private static ushort QuantizeRotation(float deg) =>
            (ushort)Math.Round(((deg % 360f + 360f) % 360f) * (65536f / 360f));
        private static float DequantizeRotation(ushort v) => v * (360f / 65536f);

        public static byte[] BuildConnectRequest(ushort sequence)
        {
            var buffer = new byte[ProtocolConstants.MaxDatagramBytes];
            var writer = new ByteWriter(buffer);
            var header = new PacketHeader();
            header.Reset();
            header.packetSequence = sequence;
            header.payloadBytes = ProtocolConstants.MessageFrameHeaderSize;
            writer.WriteHeader(header);
            var frame = new MessageFrame { messageType = (byte)MessageType.ConnectRequest };
            writer.WriteFrame(frame);
            var result = new byte[writer.Written];
            Array.Copy(buffer, result, result.Length);
            return result;
        }

        public static byte[] BuildInputBundle(
            uint sessionId, ushort sequence, ushort ackSeq, uint ackBits,
            uint clientTick, sbyte moveX, sbyte moveY, ushort aimAngle,
            ushort inputSeq, ushort buttons)
        {
            var buffer = new byte[ProtocolConstants.MaxDatagramBytes];
            var bodyBuf = new byte[256];
            var body = new ByteWriter(bodyBuf);
            body.WriteU32(clientTick);
            body.WriteU16(0);
            body.WriteU8(1);
            body.WriteU16(inputSeq);
            body.WriteU32(clientTick);
            body.WriteU8((byte)moveX);
            body.WriteU8((byte)moveY);
            body.WriteU16(aimAngle);
            body.WriteU16(buttons);
            ushort bodyLen = (ushort)body.Written;

            var writer = new ByteWriter(buffer);
            var header = new PacketHeader();
            header.Reset();
            header.sessionId = sessionId;
            header.packetSequence = sequence;
            header.ackSequence = ackSeq;
            header.ackBits = ackBits;
            header.senderTick = clientTick;
            header.payloadBytes = (ushort)(ProtocolConstants.MessageFrameHeaderSize + bodyLen);
            writer.WriteHeader(header);
            var frame = new MessageFrame { messageType = (byte)MessageType.InputBundle, bodyBytes = bodyLen };
            writer.WriteFrame(frame);
            writer.WriteBytes(bodyBuf, 0, bodyLen);
            var result = new byte[writer.Written];
            Array.Copy(buffer, result, result.Length);
            return result;
        }

        public static bool TryDecodeFullSnapshot(ByteReader reader, ref SnapshotData snap)
        {
            snap.serverTick = reader.ReadU32();
            snap.lastProcessedInput = reader.ReadU16();
            ushort count = reader.ReadU16();
            snap.entities = new SnapshotEntity[count];
            for (int i = 0; i < count; i++)
            {
                snap.entities[i] = new SnapshotEntity
                {
                    entityId = reader.ReadU32(),
                    prefabId = reader.ReadU16(),
                    positionX = DequantizePosition((short)reader.ReadU16()),
                    positionY = DequantizePosition((short)reader.ReadU16()),
                    velocityX = DequantizeVelocity((short)reader.ReadU16()),
                    velocityY = DequantizeVelocity((short)reader.ReadU16()),
                    rotationDeg = DequantizeRotation(reader.ReadU16()),
                    health = reader.ReadU16(),
                    stateFlags = reader.ReadU16(),
                };
            }
            return true;
        }

        public static bool TryDecodeDeltaSnapshot(ByteReader reader, ref SnapshotData snap,
            SnapshotData baseline)
        {
            snap.serverTick = reader.ReadU32();
            snap.lastProcessedInput = reader.ReadU16();
            ushort entryCount = reader.ReadU16();
            var entities = new List<SnapshotEntity>(baseline.entities);

            for (int i = 0; i < entryCount; i++)
            {
                uint eid = reader.ReadU32();
                byte flags = reader.ReadU8();

                if ((flags & 1) != 0) // Remove
                {
                    entities.RemoveAll(e => e.entityId == eid);
                }
                else if ((flags & 2) != 0) // Spawn
                {
                    entities.Add(new SnapshotEntity
                    {
                        entityId = eid,
                        prefabId = reader.ReadU16(),
                        positionX = DequantizePosition((short)reader.ReadU16()),
                        positionY = DequantizePosition((short)reader.ReadU16()),
                        velocityX = DequantizeVelocity((short)reader.ReadU16()),
                        velocityY = DequantizeVelocity((short)reader.ReadU16()),
                        rotationDeg = DequantizeRotation(reader.ReadU16()),
                        health = reader.ReadU16(),
                        stateFlags = reader.ReadU16(),
                    });
                }
                else // Update
                {
                    byte mask = reader.ReadU8();
                    int idx = entities.FindIndex(e => e.entityId == eid);
                    if (idx < 0) return false;
                    var ent = entities[idx];
                    if ((mask & 0x01) != 0) ent.positionX = DequantizePosition((short)reader.ReadU16());
                    if ((mask & 0x02) != 0) ent.positionY = DequantizePosition((short)reader.ReadU16());
                    if ((mask & 0x04) != 0) ent.velocityX = DequantizeVelocity((short)reader.ReadU16());
                    if ((mask & 0x08) != 0) ent.velocityY = DequantizeVelocity((short)reader.ReadU16());
                    if ((mask & 0x10) != 0) ent.rotationDeg = DequantizeRotation(reader.ReadU16());
                    if ((mask & 0x20) != 0) ent.health = reader.ReadU16();
                    if ((mask & 0x40) != 0) ent.stateFlags = reader.ReadU16();
                    entities[idx] = ent;
                }
            }
            snap.entities = entities.ToArray();
            return true;
        }
    }

    public struct SnapshotData
    {
        public ushort snapshotId;
        public ushort baselineId;
        public uint serverTick;
        public ushort lastProcessedInput;
        public SnapshotEntity[] entities;
    }

    public struct SnapshotEntity
    {
        public uint entityId;
        public ushort prefabId;
        public float positionX;
        public float positionY;
        public float velocityX;
        public float velocityY;
        public float rotationDeg;
        public ushort health;
        public ushort stateFlags;
    }
}
