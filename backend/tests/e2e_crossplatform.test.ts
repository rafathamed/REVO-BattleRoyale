import { io as createSocket, Socket } from 'socket.io-client';
import { v4 as uuidv4 } from 'uuid';
import crypto from 'crypto';

const BASE_URL = process.env.TEST_BACKEND_URL || 'http://127.0.0.1:4000';

async function autoBoot(platform: 'ANDROID' | 'IOS' | 'WINDOWS', preferredUsername?: string) {
  const deviceIdentityId = uuidv4();
  const deviceSecret = crypto.randomBytes(32).toString('hex');
  const res = await fetch(`${BASE_URL}/api/identity/auto-connect`, {
    method: 'POST', headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ deviceIdentityId, deviceSecret, platform, ...(preferredUsername ? { preferredUsername } : {}) }),
  });
  if (!res.ok) throw new Error(`Auto-connect failed (${platform}): ${res.status}`);
  const data = (await res.json()) as { token: string; player: { id: string; username: string } };
  const socket: Socket = createSocket(BASE_URL, { auth: { token: data.token }, transports: ['websocket'] });
  const bootstrap: any = await new Promise((resolve, reject) => { socket.once('revo:bootstrap', resolve); socket.once('connect_error', reject); });
  return { platform, deviceIdentityId, deviceSecret, token: data.token, player: data.player, socket, bootstrap };
}

async function run() {
  const android = await autoBoot('ANDROID', 'ريفو_لاعب');
  if (android.player.username !== 'ريفو_لاعب') throw new Error('Arabic preferred username was not preserved');
  const ios = await autoBoot('IOS');
  const win = await autoBoot('WINDOWS');

  const plats = new Set(win.bootstrap.onlinePlayers.map((p: any) => p.platform));
  if (!plats.has('ANDROID') || !plats.has('IOS') || !plats.has('WINDOWS')) throw new Error('Cross-platform presence failed');
  if (!android.bootstrap.voice?.channelId) throw new Error('Global voice missing');

  const roomRes: any = await new Promise((r) => android.socket.emit('room:create', { name: 'REVO Squad', mode: 'SQUAD', mapId: 'REVO_CITY', isPrivate: false }, r));
  await new Promise((r) => ios.socket.emit('room:join', { roomId: roomRes.room.roomId }, r));
  const winJoin: any = await new Promise((r) => win.socket.emit('room:join', { roomId: roomRes.room.roomId }, r));
  if (winJoin.room.players.length !== 3) throw new Error('Room join mismatch');

  const alloc: any = await new Promise((r) => android.socket.emit('room:start_match', { roomId: roomRes.room.roomId }, r));
  if (!alloc.ok || !alloc.server?.matchId) throw new Error('Dedicated server allocation failed');

  const relogin = await (await fetch(`${BASE_URL}/api/identity/auto-connect`, {
    method: 'POST', headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ deviceIdentityId: android.deviceIdentityId, deviceSecret: android.deviceSecret, platform: 'ANDROID' }),
  })).json() as { isNewPlayer: boolean; player: { id: string } };
  if (relogin.isNewPlayer || relogin.player.id !== android.player.id) throw new Error('Device profile recognition failed');

  android.socket.disconnect(); ios.socket.disconnect(); win.socket.disconnect();
  console.log('[ALL REVO E2E CHECKS PASSED]');
}

run().catch((e) => { console.error(e); process.exit(1); });
