import { Router } from 'express';
import { Server } from 'socket.io';
import { z } from 'zod';
import { db } from './db';
import { AuthRequest, requireAuth } from './identity.service';

export function createSocialRouter(io: Server) {
  const router = Router();
  router.use(requireAuth);

  router.get('/search', async (req: AuthRequest, res) => {
    const q = String(req.query.q || '').trim();
    if (q.length < 2) return res.json({ players: [] });
    const r = await db.query(
      `SELECT id, public_id, username, avatar_url, level, rank_name, last_platform, country_code
       FROM players WHERE (username ILIKE $1 OR public_id ILIKE $1) AND id <> $2 AND is_banned = FALSE LIMIT 30`,
      [`%${q}%`, req.user!.playerId]
    );
    res.json({ players: r.rows });
  });

  router.post('/friends/request', async (req: AuthRequest, res) => {
    const { targetPlayerId } = req.body;
    if (!targetPlayerId || targetPlayerId === req.user!.playerId) return res.status(400).json({ error: 'INVALID_TARGET' });
    await db.query(
      `INSERT INTO friendships (requester_id, addressee_id, status) VALUES ($1, $2, 'PENDING') ON CONFLICT DO NOTHING`,
      [req.user!.playerId, targetPlayerId]
    );
    io.to(`player:${targetPlayerId}`).emit('social:friend_request', { fromPlayerId: req.user!.playerId, fromUsername: req.user!.username, fromPlatform: req.user!.platform });
    res.json({ ok: true });
  });

  router.post('/friends/accept', async (req: AuthRequest, res) => {
    const r = await db.query(`UPDATE friendships SET status = 'ACCEPTED' WHERE requester_id = $1 AND addressee_id = $2 AND status = 'PENDING'`, [req.body.requesterId, req.user!.playerId]);
    if (!r.rowCount) return res.status(404).json({ error: 'REQUEST_NOT_FOUND' });
    io.to(`player:${req.body.requesterId}`).emit('social:friend_accepted', { playerId: req.user!.playerId, username: req.user!.username });
    res.json({ ok: true });
  });

  router.get('/friends', async (req: AuthRequest, res) => {
    const pid = req.user!.playerId;
    const r = await db.query(
      `SELECT p.id, p.public_id, p.username, p.avatar_url, p.level, p.rank_name, p.last_platform, f.status
       FROM friendships f JOIN players p ON p.id = CASE WHEN f.requester_id = $1 THEN f.addressee_id ELSE f.requester_id END
       WHERE (f.requester_id = $1 OR f.addressee_id = $1) AND f.status IN ('ACCEPTED', 'PENDING')`,
      [pid]
    );
    res.json({ friends: r.rows });
  });

  router.delete('/friends/:targetId', async (req: AuthRequest, res) => {
    await db.query(`DELETE FROM friendships WHERE (requester_id = $1 AND addressee_id = $2) OR (requester_id = $2 AND addressee_id = $1)`, [req.user!.playerId, req.params.targetId]);
    res.json({ ok: true });
  });

  router.post('/block', async (req: AuthRequest, res) => {
    await db.query(`INSERT INTO friendships (requester_id, addressee_id, status) VALUES ($1, $2, 'BLOCKED') ON CONFLICT (requester_id, addressee_id) DO UPDATE SET status = 'BLOCKED'`, [req.user!.playerId, req.body.targetPlayerId]);
    res.json({ ok: true });
  });

  router.post('/chats', async (req: AuthRequest, res) => {
    const parsed = z.object({ isGroup: z.boolean().default(false), title: z.string().max(64).optional(), memberIds: z.array(z.string().uuid()).min(1).max(30) }).safeParse(req.body);
    if (!parsed.success) return res.status(400).json({ error: parsed.error.flatten() });
    const members = Array.from(new Set([req.user!.playerId, ...parsed.data.memberIds]));
    const client = await db.connect();
    try {
      await client.query('BEGIN');
      const t = (await client.query(`INSERT INTO chat_threads (is_group, title, created_by) VALUES ($1, $2, $3) RETURNING *`, [parsed.data.isGroup, parsed.data.title || null, req.user!.playerId])).rows[0];
      for (const m of members) await client.query(`INSERT INTO chat_thread_members (thread_id, player_id) VALUES ($1, $2)`, [t.id, m]);
      await client.query('COMMIT');
      res.status(201).json({ thread: t, members });
    } catch {
      await client.query('ROLLBACK');
      res.status(500).json({ error: 'INTERNAL_ERROR' });
    } finally {
      client.release();
    }
  });

  router.post('/chats/:threadId/messages', async (req: AuthRequest, res) => {
    const body = String(req.body.body || '').trim();
    if (!body || body.length > 1000) return res.status(400).json({ error: 'INVALID_MESSAGE' });
    const check = await db.query(`SELECT 1 FROM chat_thread_members WHERE thread_id = $1 AND player_id = $2`, [req.params.threadId, req.user!.playerId]);
    if (!check.rowCount) return res.status(403).json({ error: 'NOT_A_MEMBER' });
    const msg = (await db.query(`INSERT INTO chat_messages (thread_id, sender_id, body) VALUES ($1, $2, $3) RETURNING *`, [req.params.threadId, req.user!.playerId, body])).rows[0];
    const members = await db.query(`SELECT player_id FROM chat_thread_members WHERE thread_id = $1`, [req.params.threadId]);
    for (const row of members.rows) io.to(`player:${row.player_id}`).emit('chat:message_received', { ...msg, senderUsername: req.user!.username });
    res.status(201).json({ message: msg });
  });

  router.get('/chats/:threadId/messages', async (req: AuthRequest, res) => {
    const r = await db.query(
      `SELECT m.id, m.thread_id, m.sender_id, p.username AS sender_username, m.body, m.created_at
       FROM chat_messages m LEFT JOIN players p ON p.id = m.sender_id WHERE m.thread_id = $1 ORDER BY m.created_at DESC LIMIT 50`,
      [req.params.threadId]
    );
    res.json({ messages: r.rows.reverse() });
  });

  router.post('/report', async (req: AuthRequest, res) => {
    const parsed = z.object({ reportedPlayerId: z.string().uuid(), matchId: z.string().uuid().optional(), reason: z.enum(['AIMBOT', 'SPEEDHACK', 'VOICE_ABUSE', 'HARASSMENT', 'TEAMING']), details: z.string().max(500).optional() }).safeParse(req.body);
    if (!parsed.success) return res.status(400).json({ error: parsed.error.flatten() });
    await db.query(`INSERT INTO player_reports (reporter_id, reported_id, match_id, reason, details) VALUES ($1, $2, $3, $4, $5)`, [req.user!.playerId, parsed.data.reportedPlayerId, parsed.data.matchId || null, parsed.data.reason, parsed.data.details || null]);
    res.status(201).json({ ok: true });
  });

  return router;
}
