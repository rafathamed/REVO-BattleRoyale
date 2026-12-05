import { Router, Request, Response } from 'express';
import { z } from 'zod';
import { db } from './db';
import { AuthRequest, requireAuth } from './identity.service';

const SERVER_SECRET = process.env.DEDICATED_SERVER_SECRET || '';

function computeRankTier(pts: number): string {
  if (pts >= 4200) return 'REVO_LEGEND';
  if (pts >= 3600) return 'MASTER';
  if (pts >= 3000) return 'DIAMOND';
  if (pts >= 2400) return 'PLATINUM';
  if (pts >= 1800) return 'GOLD';
  if (pts >= 1300) return 'SILVER';
  return 'BRONZE';
}

export const progressionRouter = Router();

progressionRouter.post('/internal/match-results', async (req: Request, res: Response) => {
  if (!SERVER_SECRET || req.headers['x-revo-server-secret'] !== SERVER_SECRET) return res.status(403).json({ error: 'FORBIDDEN_SERVER_ONLY' });

  const parsed = z.object({
    matchId: z.string().uuid(),
    mapId: z.enum(['REVO_ISLAND', 'REVO_CITY', 'REVO_DESERT']),
    mode: z.enum(['SOLO', 'DUO', 'SQUAD', 'CUSTOM', 'TRAINING']),
    serverRegion: z.string(),
    startedAt: z.string(),
    endedAt: z.string(),
    participants: z.array(z.object({
      playerId: z.string().uuid(),
      platform: z.enum(['ANDROID', 'IOS', 'WINDOWS']),
      placement: z.number().int().min(1),
      kills: z.number().int().min(0),
      damage: z.number().int().min(0),
      playtimeSeconds: z.number().int().min(0),
    })),
  }).safeParse(req.body);
  if (!parsed.success) return res.status(400).json({ error: parsed.error.flatten() });

  const data = parsed.data;
  const client = await db.connect();
  try {
    await client.query('BEGIN');
    await client.query(`INSERT INTO match_history (id, map_id, mode, started_at, ended_at, server_region) VALUES ($1, $2, $3, $4, $5, $6)`, [data.matchId, data.mapId, data.mode, data.startedAt, data.endedAt, data.serverRegion]);

    for (const p of data.participants) {
      const xpEarned = p.kills * 80 + (p.placement === 1 ? 500 : Math.max(50, 300 - p.placement * 5));
      const coinsEarned = Math.floor(xpEarned * 0.4);
      const rankDelta = p.placement === 1 ? 45 : p.placement <= 5 ? 25 : p.placement <= 15 ? 10 : -12;

      await client.query(`INSERT INTO match_participants (match_id, player_id, platform, placement, kills, damage, xp_earned, rank_delta) VALUES ($1, $2, $3, $4, $5, $6, $7, $8)`, [data.matchId, p.playerId, p.platform, p.placement, p.kills, p.damage, xpEarned, rankDelta]);
      await client.query(`UPDATE player_stats SET matches_played = matches_played + 1, wins = wins + $2, kills = kills + $3, deaths = deaths + $4, damage_dealt = damage_dealt + $5, playtime_seconds = playtime_seconds + $6 WHERE player_id = $1`, [p.playerId, p.placement === 1 ? 1 : 0, p.kills, p.placement === 1 ? 0 : 1, p.damage, p.playtimeSeconds]);

      const cur = await client.query(`SELECT xp, rank_points FROM players WHERE id = $1 FOR UPDATE`, [p.playerId]);
      if (cur.rowCount) {
        const newXp = Number(cur.rows[0].xp) + xpEarned;
        const newLevel = Math.floor(Math.sqrt(newXp / 250)) + 1;
        const newPts = Math.max(800, Number(cur.rows[0].rank_points) + rankDelta);
        await client.query(`UPDATE players SET xp = $1, level = $2, rank_points = $3, rank_name = $4, updated_at = NOW() WHERE id = $5`, [newXp, newLevel, newPts, computeRankTier(newPts), p.playerId]);
        await client.query(`UPDATE player_wallets SET coins = coins + $1, updated_at = NOW() WHERE player_id = $2`, [coinsEarned, p.playerId]);
      }
    }
    await client.query('COMMIT');
    res.json({ ok: true });
  } catch (err) {
    await client.query('ROLLBACK');
    console.error('[MatchResults]', err);
    res.status(500).json({ error: 'FAILED_TO_SAVE_MATCH' });
  } finally {
    client.release();
  }
});

progressionRouter.post('/internal/anticheat-event', async (req: Request, res: Response) => {
  if (!SERVER_SECRET || req.headers['x-revo-server-secret'] !== SERVER_SECRET) return res.status(403).json({ error: 'FORBIDDEN_SERVER_ONLY' });
  const { playerId, matchId, violationType, severity, payload } = req.body;
  await db.query(`INSERT INTO anticheat_logs (player_id, match_id, violation_type, severity, payload) VALUES ($1, $2, $3, $4, $5)`, [playerId, matchId || null, violationType, severity, JSON.stringify(payload || {})]);
  if (severity >= 9) await db.query(`UPDATE players SET is_banned = TRUE WHERE id = $1`, [playerId]);
  res.json({ ok: true });
});

progressionRouter.get('/leaderboard', async (_req, res) => {
  const r = await db.query(`SELECT p.id, p.public_id, p.username, p.level, p.rank_name, p.rank_points, p.last_platform, s.wins, s.kills FROM players p JOIN player_stats s ON s.player_id = p.id WHERE p.is_banned = FALSE ORDER BY p.rank_points DESC LIMIT 100`);
  res.json({ leaderboard: r.rows });
});

progressionRouter.get('/store/catalog', requireAuth, async (req: AuthRequest, res) => {
  const [catalog, wallet, owned] = await Promise.all([
    db.query(`SELECT * FROM store_catalog WHERE is_active = TRUE ORDER BY category, price_coins`),
    db.query(`SELECT coins, gems FROM player_wallets WHERE player_id = $1`, [req.user!.playerId]),
    db.query(`SELECT item_sku, is_equipped FROM player_inventory WHERE player_id = $1`, [req.user!.playerId]),
  ]);
  res.json({ catalog: catalog.rows, wallet: wallet.rows[0] || { coins: 0, gems: 0 }, owned: owned.rows });
});

progressionRouter.post('/store/purchase', requireAuth, async (req: AuthRequest, res) => {
  const client = await db.connect();
  try {
    await client.query('BEGIN');
    const item = (await client.query(`SELECT * FROM store_catalog WHERE sku = $1 AND is_active = TRUE`, [req.body.sku])).rows[0];
    if (!item) { await client.query('ROLLBACK'); return res.status(404).json({ error: 'ITEM_NOT_FOUND' }); }
    const wallet = (await client.query(`SELECT coins, gems FROM player_wallets WHERE player_id = $1 FOR UPDATE`, [req.user!.playerId])).rows[0];
    if (Number(wallet.coins) < item.price_coins || Number(wallet.gems) < item.price_gems) { await client.query('ROLLBACK'); return res.status(400).json({ error: 'INSUFFICIENT_FUNDS' }); }
    await client.query(`UPDATE player_wallets SET coins = coins - $1, gems = gems - $2 WHERE player_id = $3`, [item.price_coins, item.price_gems, req.user!.playerId]);
    await client.query(`INSERT INTO player_inventory (player_id, item_sku, category, is_equipped) VALUES ($1, $2, $3, FALSE)`, [req.user!.playerId, item.sku, item.category]);
    await client.query('COMMIT');
    res.json({ ok: true, purchasedSku: item.sku });
  } catch (err: any) {
    await client.query('ROLLBACK');
    res.status(err.code === '23505' ? 409 : 500).json({ error: err.code === '23505' ? 'ALREADY_OWNED' : 'PURCHASE_FAILED' });
  } finally {
    client.release();
  }
});

progressionRouter.post('/inventory/equip', requireAuth, async (req: AuthRequest, res) => {
  const item = (await db.query(`SELECT category FROM player_inventory WHERE player_id = $1 AND item_sku = $2`, [req.user!.playerId, req.body.sku])).rows[0];
  if (!item) return res.status(404).json({ error: 'ITEM_NOT_OWNED' });
  await db.query(`UPDATE player_inventory SET is_equipped = (item_sku = $1) WHERE player_id = $2 AND category = $3`, [req.body.sku, req.user!.playerId, item.category]);
  res.json({ ok: true, equippedSku: req.body.sku });
});
