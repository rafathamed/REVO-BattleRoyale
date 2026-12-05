export interface AllocatedDedicatedServer {
  matchId: string;
  ip: string;
  port: number;
  nodeName: string;
}

export async function allocateDedicatedServer(params: {
  matchId: string;
  mapId: string;
  mode: string;
  maxPlayers: number;
  fillWithBots: boolean;
}): Promise<AllocatedDedicatedServer> {
  const allocatorUrl = process.env.AGONES_ALLOCATOR_URL;
  if (!allocatorUrl) {
    return {
      matchId: params.matchId,
      ip: process.env.DEDICATED_SERVER_HOST || '127.0.0.1',
      port: parseInt(process.env.DEDICATED_SERVER_PORT || '7777', 10),
      nodeName: 'local-dev-server',
    };
  }
  const resp = await fetch(allocatorUrl, {
    method: 'POST',
    headers: {
      'Content-Type': 'application/json',
      ...(process.env.AGONES_API_TOKEN ? { Authorization: `Bearer ${process.env.AGONES_API_TOKEN}` } : {}),
    },
    body: JSON.stringify({
      namespace: process.env.AGONES_NAMESPACE || 'revo-gameservers',
      gameServerSelectors: [{ matchLabels: { 'agones.dev/fleet': 'revo-br-dedicated-fleet' } }],
      metadata: { annotations: { 'revo.game/match-id': params.matchId, 'revo.game/map-id': params.mapId, 'revo.game/mode': params.mode } },
    }),
  });
  if (!resp.ok) throw new Error(`AGONES_ALLOCATION_FAILED_${resp.status}`);
  const data = (await resp.json()) as { address: string; ports: Array<{ name: string; port: number }>; nodeName: string };
  const port = data.ports.find((p) => p.name === 'game-udp')?.port || data.ports[0]?.port || 7777;
  return { matchId: params.matchId, ip: data.address, port, nodeName: data.nodeName || 'agones-node' };
}
