import { Express } from 'express';
import { Server, Socket } from 'socket.io';
import jwt from 'jsonwebtoken';
import { v4 as uuidv4 } from 'uuid';
import { db } from './db';
import { VoiceService } from './voice.service';
import { allocateDedicatedServer } from './agones.allocator';

type Platform = 'ANDROID' | 'IOS' | 'WINDOWS';
type PlayerStatus = 'ONLINE' | 'IN_LOBBY' | 'IN_ROOM' | 'IN_MATCH' | 'IN_TRAINING' | 'OFFLINE';
type GameMode = 'SOLO' | 'DUO' | 'SQUAD' | 'CUSTOM' | 'TRAINING';
type MapId = 'REVO_ISLAND' | 'REVO_CITY' | 'REVO_DESERT';

interface OnlinePlayer {
  playerId: string; publicId: string; username: string; avatarUrl: string;
  level: number; countryCode?: string; platform: Platform; status: PlayerStatus;
  roomId?: string; voiceChannelId?: string; isMicActive: boolean; socketId: string; region: string;
}

interface GameRoom {
  roomId: string; code: string; name: string; description?: string; ownerId: string;
  isPrivate: boolean; password?: string; mode: GameMode; mapId: MapId;
  maxPlayers: number; teamSize: number; fillWithBots: boolean; allowProximityVoice: boolean;
  status: 'WAITING' | 'LAUNCHING' | 'IN_MATCH'; voiceChannelId: string;
  players: Map<string, { playerId: string; teamIndex: number; isReady: boolean; isMuted: boolean }>;
}

const MAPS_CATALOG = [
  { id: 'REVO_ISLAND', name: 'REVO ISLAND', size: '2x2 km', recommendedPlayers: 40, weather: 'Tropical Sunny' },
  { id: 'REVO_CITY',   name: 'REVO CITY',   size: '1.8x1.8 km', recommendedPlayers: 40, weather: 'Clear Dusk' },
  { id: 'REVO_DESERT', name: 'REVO DESERT', size: '2.2x2.2 km', recommendedPlayers: 48, weather: 'Arid Bright' },
];

export function registerRealtimeHandlers(app: Express, io: Server, voiceService: VoiceService) {
  const JWT_SECRET = process.env.JWT_SECRET || '';
  const onlinePlayers = new Map<string, OnlinePlayer>();
  const rooms = new Map<string, GameRoom>();

  const serializeRoom = (r: GameRoom) => ({
    roomId: r.roomId, code: r.code, name: r.name, description: r.description, ownerId: r.ownerId,
    isPrivate: r.isPrivate, hasPassword: Boolean(r.password), mode: r.mode, mapId: r.mapId,
    maxPlayers: r.maxPlayers, teamSize: r.teamSize, fillWithBots: r.fillWithBots,
    allowProximityVoice: r.allowProximityVoice, status: r.status, voiceChannelId: r.voiceChannelId,
    players: Array.from(r.players.values()).map((m) => {
      const info = onlinePlayers.get(m.playerId);
      return { ...m, username: info?.username, platform: info?.platform, avatarUrl: info?.avatarUrl, level: info?.level };
    }),
  });

  app.get('/api/maps', (_req, res) => res.json({ maps: MAPS_CATALOG }));
  app.get('/api/rooms/public', (_req, res) => {
    res.json({ rooms: Array.from(rooms.values()).filter((r) => !r.isPrivate && r.status === 'WAITING').map(serializeRoom) });
  });
  app.get('/api/online-players', (req, res) => {
    const page = Math.max(1, parseInt(String(req.query.page || '1'), 10));
    const limit = Math.min(100, Math.max(1, parseInt(String(req.query.limit || '30'), 10)));
    const search = String(req.query.search || '').trim().toLowerCase();
    const country = String(req.query.country || '').trim().toUpperCase();
    let list = Array.from(onlinePlayers.values());
    if (search) list = list.filter((p) => p.username.toLowerCase().includes(search) || p.publicId.toLowerCase().includes(search));
    if (country) list = list.filter((p) => p.countryCode === country);
    res.json({ page, limit, total: list.length, items: list.slice((page - 1) * limit, page * limit).map(({ socketId, ...pub }) => pub) });
  });

  io.use((socket, next) => {
    const token = socket.handshake.auth?.token || socket.handshake.query?.token;
    if (!token || typeof token !== 'string') return next(new Error('MISSING_TOKEN'));
    try { (socket as any).user = jwt.verify(token, JWT_SECRET); next(); } catch { next(new Error('INVALID_TOKEN')); }
  });

  io.on('connection', async (socket: Socket) => {
    const session = (socket as any).user as { playerId: string; publicId: string; username: string; platform: Platform };
    const currentPlayerId = session.playerId;

    const dbRow = (await db.query(`SELECT avatar_url, level, country_code, username FROM players WHERE id = $1`, [currentPlayerId])).rows[0] || { avatar_url: '/assets/avatars/default.png', level: 1, username: session.username };
    const prev = onlinePlayers.get(currentPlayerId);
    const region = String(socket.handshake.query?.region || 'global');
    const globalVoiceChannel = prev?.voiceChannelId || await voiceService.assignGlobalVoiceShard(region, currentPlayerId);

    const player: OnlinePlayer = {
      playerId: currentPlayerId, publicId: session.publicId, username: dbRow.username, avatarUrl: dbRow.avatar_url,
      level: dbRow.level, countryCode: dbRow.country_code, platform: session.platform,
      status: prev?.roomId ? 'IN_ROOM' : 'IN_LOBBY', roomId: prev?.roomId, voiceChannelId: globalVoiceChannel,
      isMicActive: true, socketId: socket.id, region,
    };

    onlinePlayers.set(currentPlayerId, player);
    socket.join(`player:${currentPlayerId}`);
    socket.join('lobby:presence');
    if (player.roomId) socket.join(`room:${player.roomId}`);

    const voiceAuth = await voiceService.createVoiceToken({ playerId: player.playerId, username: player.username, platform: player.platform, channelId: globalVoiceChannel });

    socket.emit('revo:bootstrap', {
      self: { ...player, socketId: undefined },
      onlinePlayers: Array.from(onlinePlayers.values()).slice(0, 100).map(({ socketId, ...pub }) => pub),
      totalOnlineCount: onlinePlayers.size,
      publicRooms: Array.from(rooms.values()).filter((r) => !r.isPrivate && r.status === 'WAITING').map(serializeRoom),
      maps: MAPS_CATALOG,
      voice: voiceAuth,
    });
    socket.to('lobby:presence').emit('presence:player_joined', { ...player, socketId: undefined });

    socket.on('room:create', async (cfg, ack) => {
      const creator = onlinePlayers.get(currentPlayerId);
      if (!creator) return ack?.({ ok: false, error: 'PLAYER_NOT_FOUND' });
      const mode: GameMode = cfg.mode || 'SOLO';
      const teamSize = mode === 'SOLO' || mode === 'TRAINING' ? 1 : mode === 'DUO' ? 2 : 4;
      const roomId = uuidv4();
      const room: GameRoom = {
        roomId, code: Math.random().toString(36).substring(2, 8).toUpperCase(),
        name: cfg.name || `${creator.username}'s Room`, description: cfg.description, ownerId: creator.playerId,
        isPrivate: Boolean(cfg.isPrivate), password: cfg.password || undefined, mode, mapId: cfg.mapId || 'REVO_ISLAND',
        maxPlayers: cfg.maxPlayers || 40, teamSize, fillWithBots: cfg.fillWithBots ?? true,
        allowProximityVoice: cfg.allowProximityVoice ?? true, status: 'WAITING', voiceChannelId: `room:${roomId}`,
        players: new Map([[creator.playerId, { playerId: creator.playerId, teamIndex: 1, isReady: true, isMuted: false }]]),
      };
      rooms.set(roomId, room);
      creator.status = 'IN_ROOM';
      creator.roomId = roomId;
      socket.join(`room:${roomId}`);
      const roomVoice = await voiceService.createVoiceToken({ playerId: creator.playerId, username: creator.username, platform: creator.platform, channelId: room.voiceChannelId });
      io.to('lobby:presence').emit('presence:player_updated', { playerId: creator.playerId, status: 'IN_ROOM', roomId });
      ack?.({ ok: true, room: serializeRoom(room), voice: roomVoice });
    });

    socket.on('room:invite', ({ roomId, targetPlayerId }, ack) => {
      const room = rooms.get(roomId);
      const inviter = onlinePlayers.get(currentPlayerId);
      if (!room || !inviter || !onlinePlayers.has(targetPlayerId)) return ack?.({ ok: false, error: 'NOT_FOUND' });
      io.to(`player:${targetPlayerId}`).emit('room:invite_received', {
        roomId: room.roomId, code: room.code, name: room.name, mode: room.mode, mapId: room.mapId,
        inviter: { playerId: inviter.playerId, username: inviter.username, platform: inviter.platform },
      });
      ack?.({ ok: true });
    });

    socket.on('room:join', async ({ roomId, code, password }, ack) => {
      const p = onlinePlayers.get(currentPlayerId);
      const room = roomId ? rooms.get(roomId) : Array.from(rooms.values()).find((r) => r.code === code);
      if (!p || !room) return ack?.({ ok: false, error: 'ROOM_NOT_FOUND' });
      if (room.players.size >= room.maxPlayers) return ack?.({ ok: false, error: 'ROOM_FULL' });
      if (room.isPrivate && room.password && room.password !== password) return ack?.({ ok: false, error: 'INVALID_PASSWORD' });
      room.players.set(p.playerId, { playerId: p.playerId, teamIndex: Math.floor(room.players.size / room.teamSize) + 1, isReady: false, isMuted: false });
      p.status = 'IN_ROOM';
      p.roomId = room.roomId;
      socket.join(`room:${room.roomId}`);
      const roomVoice = await voiceService.createVoiceToken({ playerId: p.playerId, username: p.username, platform: p.platform, channelId: room.voiceChannelId });
      io.to(`room:${room.roomId}`).emit('room:updated', serializeRoom(room));
      io.to('lobby:presence').emit('presence:player_updated', { playerId: p.playerId, status: 'IN_ROOM', roomId: room.roomId });
      ack?.({ ok: true, room: serializeRoom(room), voice: roomVoice });
    });

    socket.on('room:kick', ({ roomId, targetPlayerId }, ack) => {
      const room = rooms.get(roomId);
      if (!room || room.ownerId !== currentPlayerId) return ack?.({ ok: false, error: 'OWNER_ONLY' });
      room.players.delete(targetPlayerId);
      const t = onlinePlayers.get(targetPlayerId);
      if (t) { t.status = 'IN_LOBBY'; t.roomId = undefined; }
      io.to(`player:${targetPlayerId}`).emit('room:kicked', { roomId });
      io.to(`room:${roomId}`).emit('room:updated', serializeRoom(room));
      ack?.({ ok: true });
    });

    socket.on('room:transfer_owner', ({ roomId, newOwnerId }, ack) => {
      const room = rooms.get(roomId);
      if (!room || room.ownerId !== currentPlayerId || !room.players.has(newOwnerId)) return ack?.({ ok: false, error: 'INVALID_TRANSFER' });
      room.ownerId = newOwnerId;
      io.to(`room:${roomId}`).emit('room:updated', serializeRoom(room));
      ack?.({ ok: true });
    });

    socket.on('room:start_match', async ({ roomId }, ack) => {
      const room = rooms.get(roomId);
      if (!room || room.ownerId !== currentPlayerId) return ack?.({ ok: false, error: 'OWNER_ONLY' });
      const matchId = uuidv4();
      room.status = 'LAUNCHING';
      try {
        const alloc = await allocateDedicatedServer({ matchId, mapId: room.mapId, mode: room.mode, maxPlayers: room.maxPlayers, fillWithBots: room.fillWithBots });
        room.status = 'IN_MATCH';
        for (const pid of room.players.keys()) { const m = onlinePlayers.get(pid); if (m) m.status = 'IN_MATCH'; }
        const serverPayload = { ...alloc, mapId: room.mapId, mode: room.mode, fillWithBots: room.fillWithBots, maxPlayers: room.maxPlayers, matchVoiceChannelId: `match:${matchId}` };
        io.to(`room:${room.roomId}`).emit('match:allocated', serverPayload);
        ack?.({ ok: true, server: serverPayload });
      } catch (e: any) {
        room.status = 'WAITING';
        ack?.({ ok: false, error: e.message || 'ALLOCATION_FAILED' });
      }
    });

    socket.on('disconnect', async () => {
      const p = onlinePlayers.get(currentPlayerId);
      if (!p || p.socketId !== socket.id) return;
      if (p.voiceChannelId) await voiceService.leaveVoiceChannel(p.voiceChannelId, currentPlayerId);
      if (p.roomId) {
        const r = rooms.get(p.roomId);
        if (r) {
          r.players.delete(currentPlayerId);
          if (r.players.size === 0) rooms.delete(r.roomId);
          else { if (r.ownerId === currentPlayerId) r.ownerId = r.players.keys().next().value!; io.to(`room:${r.roomId}`).emit('room:updated', serializeRoom(r)); }
        }
      }
      onlinePlayers.delete(currentPlayerId);
      io.to('lobby:presence').emit('presence:player_left', { playerId: currentPlayerId });
    });
  });
}
