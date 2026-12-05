import { Router, Request, Response, NextFunction } from 'express';
import crypto from 'crypto';
import jwt from 'jsonwebtoken';
import { z } from 'zod';
import { db } from './db';

const JWT_SECRET = process.env.JWT_SECRET || '';

export interface AuthRequest extends Request {
  user?: {
    playerId: string;
    publicId: string;
    username: string;
    platform: 'ANDROID' | 'IOS' | 'WINDOWS';
  };
}

const hashSecret = (s: string) => crypto.createHash('sha256').update(s).digest('hex');
const generatePublicId = () => `RV-${crypto.randomInt(100000, 1_000_000)}`;

function signSessionToken(payload: NonNullable<AuthRequest['user']>): string {
  if (!JWT_SECRET) throw new Error('JWT_SECRET must be set');
  return jwt.sign(payload, JWT_SECRET, { expiresIn: '90d' });
}

function extractClientIp(req: Request): string {
  const xff = req.headers['x-forwarded-for'];
  if (typeof xff === 'string' && xff.length > 0) return xff.split(',')[0].trim();
  return req.ip || req.socket.remoteAddress || '0.0.0.0';
}

export function requireAuth(req: AuthRequest, res: Response, next: NextFunction) {
  const header = req.headers.authorization;
  if (!header?.startsWith('Bearer ')) return res.status(401).json({ error: 'SESSION_REQUIRED' });
  try {
    req.user = jwt.verify(header.slice(7), JWT_SECRET) as NonNullable<AuthRequest['user']>;
    next();
  } catch {
    return res.status(401).json({ error: 'INVALID_SESSION' });
  }
}

export const identityRouter = Router();

identityRouter.post('/auto-connect', async (req: Request, res: Response) => {
  const schema = z.object({
    deviceIdentityId: z.string().uuid(),
    deviceSecret: z.string().min(32).max(128),
    platform: z.enum(['ANDROID', 'IOS', 'WINDOWS']),
    preferredUsername: z.string().min(3).max(24).optional(),
    countryCode: z.string().length(2).optional(),
  });
  const parsed = schema.safeParse(req.body);
  if (!parsed.success) return res.status(400).json({ error: parsed.error.flatten() });

  const { deviceIdentityId, deviceSecret, platform, preferredUsername, countryCode } = parsed.data;
  const secretHash = hashSecret(deviceSecret);
  const clientIp = extractClientIp(req);
  const client = await db.connect();

  try {
    const existing = await client.query(
      `SELECT id, public_id, username, avatar_url, country_code, level, xp, rank_name, rank_points, device_secret_hash, is_banned
       FROM players WHERE device_identity_id = $1`,
      [deviceIdentityId]
    );

    if (existing.rowCount && existing.rows[0]) {
      const p = existing.rows[0];
      if (p.device_secret_hash !== secretHash) return res.status(403).json({ error: 'DEVICE_IDENTITY_MISMATCH' });
      if (p.is_banned) return res.status(403).json({ error: 'ACCOUNT_BANNED' });

      await client.query(
        `UPDATE players SET last_platform = $1, last_ip = $2::inet, updated_at = NOW() WHERE id = $3`,
        [platform, clientIp, p.id]
      );
      const token = signSessionToken({ playerId: p.id, publicId: p.public_id, username: p.username, platform });
      delete p.device_secret_hash;
      return res.json({ isNewPlayer: false, token, player: { ...p, last_platform: platform } });
    }

    await client.query('BEGIN');
    const publicId = generatePublicId();
    const normalizedPreferredName = preferredUsername
      ? preferredUsername.normalize('NFKC').replace(/[^a-zA-Z0-9_\u0600-\u06FF]/g, '').slice(0, 24)
      : '';
    const safeName = normalizedPreferredName.length >= 3
      ? normalizedPreferredName
      : `REVO_${crypto.randomInt(100000, 1_000_000)}`;

    const created = await client.query(
      `INSERT INTO players (public_id, username, device_identity_id, device_secret_hash, last_platform, last_ip, country_code)
       VALUES ($1, $2, $3, $4, $5, $6::inet, $7)
       RETURNING id, public_id, username, avatar_url, country_code, level, xp, rank_name, rank_points, last_platform`,
      [publicId, safeName, deviceIdentityId, secretHash, platform, clientIp, countryCode?.toUpperCase() || null]
    );
    const newPlayer = created.rows[0];
    await client.query(`INSERT INTO player_stats (player_id) VALUES ($1)`, [newPlayer.id]);
    await client.query(`INSERT INTO player_wallets (player_id) VALUES ($1)`, [newPlayer.id]);
    await client.query('COMMIT');

    const token = signSessionToken({ playerId: newPlayer.id, publicId: newPlayer.public_id, username: newPlayer.username, platform });
    return res.status(201).json({ isNewPlayer: true, token, player: newPlayer });
  } catch (err) {
    await client.query('ROLLBACK').catch(() => {});
    console.error('[AutoConnect]', err);
    return res.status(500).json({ error: 'AUTO_CONNECT_FAILED' });
  } finally {
    client.release();
  }
});

identityRouter.patch('/rename', requireAuth, async (req: AuthRequest, res) => {
  const schema = z.object({ username: z.string().min(3).max(24).regex(/^[a-zA-Z0-9_\u0600-\u06FF]+$/) });
  const parsed = schema.safeParse(req.body);
  if (!parsed.success) return res.status(400).json({ error: 'INVALID_USERNAME' });
  try {
    const r = await db.query(`UPDATE players SET username = $1, updated_at = NOW() WHERE id = $2 RETURNING id, username`, [parsed.data.username, req.user!.playerId]);
    res.json({ ok: true, player: r.rows[0] });
  } catch (err: any) {
    if (err.code === '23505') return res.status(409).json({ error: 'USERNAME_TAKEN' });
    res.status(500).json({ error: 'RENAME_FAILED' });
  }
});

identityRouter.get('/profile/:playerId', requireAuth, async (req: AuthRequest, res) => {
  const { playerId } = req.params;
  const [pRes, statsRes, invRes] = await Promise.all([
    db.query(`SELECT id, public_id, username, avatar_url, country_code, show_country, level, xp, rank_name, rank_points, last_platform FROM players WHERE id = $1`, [playerId]),
    db.query(`SELECT * FROM player_stats WHERE player_id = $1`, [playerId]),
    db.query(`SELECT item_sku, category, is_equipped FROM player_inventory WHERE player_id = $1`, [playerId]),
  ]);
  if (!pRes.rowCount) return res.status(404).json({ error: 'PLAYER_NOT_FOUND' });
  res.json({ profile: pRes.rows[0], stats: statsRes.rows[0], inventory: invRes.rows });
});
