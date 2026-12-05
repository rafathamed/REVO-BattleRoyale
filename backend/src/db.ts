import { Pool } from 'pg';
import Redis from 'ioredis';

export const db = new Pool({
  connectionString: process.env.DATABASE_URL,
  max: 30,
  idleTimeoutMillis: 30000,
});

export const redis = new Redis(process.env.REDIS_URL || 'redis://localhost:6379');
db.on('error', (err) => console.error('[PostgreSQL Error]', err));
redis.on('error', (err) => console.error('[Redis Error]', err));
