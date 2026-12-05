import 'dotenv/config';
import express from 'express';
import http from 'http';
import cors from 'cors';
import helmet from 'helmet';
import { Server } from 'socket.io';
import { redis } from './db';
import { identityRouter } from './identity.service';
import { createSocialRouter } from './social.service';
import { progressionRouter } from './progression.service';
import { VoiceService } from './voice.service';
import { registerRealtimeHandlers } from './realtime.gateway';

const app = express();
app.set('trust proxy', true);
app.use(helmet());
app.use(cors({ origin: '*', methods: ['GET', 'POST', 'PATCH', 'DELETE'] }));
app.use(express.json({ limit: '1mb' }));

const httpServer = http.createServer(app);
const io = new Server(httpServer, { cors: { origin: '*' }, transports: ['websocket', 'polling'], pingInterval: 10000, pingTimeout: 25000 });
const voiceService = new VoiceService(redis);

app.get('/health', (_req, res) => res.json({ status: 'OK', mode: 'DIRECT_AUTO_IDENTITY' }));
app.use('/api/identity', identityRouter);
app.use('/api/social', createSocialRouter(io));
app.use('/api/progression', progressionRouter);
registerRealtimeHandlers(app, io, voiceService);

const PORT = Number(process.env.PORT || 4000);
httpServer.listen(PORT, '0.0.0.0', () => console.log(`[REVO BATTLE ROYALE] Listening on 0.0.0.0:${PORT}`));
