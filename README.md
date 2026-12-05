# REVO Battle Royale

Cross-platform battle-royale project targeting **Android, iOS and Windows PC** from one Unreal Engine client, with a separate authoritative-services backend.

> **Current state:** the source archive is unpacked into this repository. The TypeScript backend and Unreal C++ gameplay foundation are included, and the missing UE project/target scaffolding has been added. This is not yet a shippable game: original maps, 3D assets, animations, UI, audio, native voice integration and platform signing still need to be completed.

## Included
- Express + Socket.IO backend, PostgreSQL schema and Redis services.
- Device-bound cross-platform identity, global presence, rooms, invites, friends/chat/reports and progression/store endpoints.
- LiveKit token service for global lobby and room voice; Agones allocation adapter and deployment examples.
- Unreal C++ foundations for character movement/stances, inventory, weapons, vehicles, safe zone, drop plane, loot, AI, game mode and voice bridge.
- GitHub Actions backend build and end-to-end test workflow.

## Backend quick start
Requirements: Node.js 20+ and Docker Compose.
```bash
cd backend
cp .env.example .env
# Replace all example secrets before exposing the service.
docker compose up -d
npm install
npm run build
npm run dev
```
Health check: `http://localhost:4000/health`.

Run the cross-platform integration test after starting PostgreSQL, Redis and the backend:
```bash
cd backend
npm run test:e2e
```

## Unreal Engine client
The project is configured for Unreal Engine **5.4**. Since local Unreal is not required for the selected workflow, follow [CLOUD_BUILD.md](CLOUD_BUILD.md) to connect a managed cloud build service. See [ue5-client/README.md](ue5-client/README.md) for engine/build details.

The game map names are placeholders. This repository does not contain cooked maps, characters, environment meshes, textures, animations, sounds, VFX, UMG Blueprints or the LiveKit native client plugin. Until those assets and integrations are created, the Unreal project is a source foundation rather than a playable finished battle royale.

## Production work still required
1. Make match state authoritative and persistent across multiple backend instances; lobby/room collections are currently process-local.
2. Finish matchmaking, dedicated-server lifecycle, reconnect/resume, results signing and anti-cheat validation.
3. Integrate and test LiveKit native audio, TURN/TLS, moderation and platform-specific microphone flows.
4. Create and optimize original compact maps, characters, animations, UI, audio, tutorials and mobile control/quality profiles.
5. Complete privacy, age-rating, crash analytics, patching, security and store-readiness work.
6. Build and test signed packages on licensed Unreal and platform-specific toolchains and physical devices.

## Security
- Never commit `.env`, signing keys, provisioning profiles or production tokens.
- Replace sample secrets and restrict CORS/ingress with TLS before public deployment.
- The Agones and LiveKit manifests are deployment examples; they do not deploy services or include credentials.