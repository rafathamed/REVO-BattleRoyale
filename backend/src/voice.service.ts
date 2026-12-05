import { AccessToken } from 'livekit-server-sdk';
import Redis from 'ioredis';

const LIVEKIT_API_KEY = process.env.LIVEKIT_API_KEY || '';
const LIVEKIT_API_SECRET = process.env.LIVEKIT_API_SECRET || '';
const LIVEKIT_WS_URL = process.env.LIVEKIT_WS_URL || 'ws://localhost:7880';
const MAX_PER_SHARD = 40;

export class VoiceService {
  constructor(private redis: Redis) {}

  async assignGlobalVoiceShard(region: string, playerId: string): Promise<string> {
    let idx = 1;
    while (true) {
      const channelId = `global:${region}:shard-${idx}`;
      const count = await this.redis.scard(`voice:members:${channelId}`);
      if (count < MAX_PER_SHARD) {
        await this.redis.sadd(`voice:members:${channelId}`, playerId);
        return channelId;
      }
      idx++;
    }
  }

  async leaveVoiceChannel(channelId: string, playerId: string): Promise<void> {
    await this.redis.srem(`voice:members:${channelId}`, playerId);
  }

  async createVoiceToken(params: { playerId: string; username: string; platform: string; channelId: string; canSpeak?: boolean }) {
    if (!LIVEKIT_API_KEY || !LIVEKIT_API_SECRET) {
      return { url: LIVEKIT_WS_URL, token: '', channelId: params.channelId, configured: false };
    }
    const at = new AccessToken(LIVEKIT_API_KEY, LIVEKIT_API_SECRET, {
      identity: params.playerId,
      name: params.username,
      metadata: JSON.stringify({ platform: params.platform }),
      ttl: '4h',
    });
    at.addGrant({ roomJoin: true, room: params.channelId, canPublish: params.canSpeak ?? true, canSubscribe: true, canPublishData: true });
    return { url: LIVEKIT_WS_URL, token: await at.toJwt(), channelId: params.channelId, configured: true };
  }
}
