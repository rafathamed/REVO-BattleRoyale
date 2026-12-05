CREATE EXTENSION IF NOT EXISTS "uuid-ossp";

CREATE TYPE platform_type AS ENUM ('ANDROID', 'IOS', 'WINDOWS');
CREATE TYPE rank_tier AS ENUM ('BRONZE', 'SILVER', 'GOLD', 'PLATINUM', 'DIAMOND', 'MASTER', 'REVO_LEGEND');
CREATE TYPE game_mode_type AS ENUM ('SOLO', 'DUO', 'SQUAD', 'CUSTOM', 'TRAINING');
CREATE TYPE map_id_type AS ENUM ('REVO_ISLAND', 'REVO_CITY', 'REVO_DESERT');

CREATE TABLE players (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    public_id VARCHAR(16) UNIQUE NOT NULL,
    username VARCHAR(32) UNIQUE NOT NULL,
    device_identity_id UUID UNIQUE NOT NULL,
    device_secret_hash TEXT NOT NULL,
    avatar_url TEXT DEFAULT '/assets/avatars/default.png',
    country_code CHAR(2),
    show_country BOOLEAN DEFAULT TRUE,
    level INT DEFAULT 1,
    xp BIGINT DEFAULT 0,
    rank_points INT DEFAULT 1000,
    rank_name rank_tier DEFAULT 'BRONZE',
    last_platform platform_type NOT NULL DEFAULT 'WINDOWS',
    last_ip INET,
    is_banned BOOLEAN DEFAULT FALSE,
    created_at TIMESTAMPTZ DEFAULT NOW(),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);
CREATE INDEX idx_players_device_id ON players(device_identity_id);

CREATE TABLE player_stats (
    player_id UUID PRIMARY KEY REFERENCES players(id) ON DELETE CASCADE,
    matches_played INT DEFAULT 0,
    wins INT DEFAULT 0,
    kills INT DEFAULT 0,
    deaths INT DEFAULT 0,
    damage_dealt BIGINT DEFAULT 0,
    playtime_seconds BIGINT DEFAULT 0
);

CREATE TABLE player_wallets (
    player_id UUID PRIMARY KEY REFERENCES players(id) ON DELETE CASCADE,
    coins BIGINT DEFAULT 1000 CHECK (coins >= 0),
    gems BIGINT DEFAULT 0 CHECK (gems >= 0),
    updated_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE TABLE friendships (
    requester_id UUID REFERENCES players(id) ON DELETE CASCADE,
    addressee_id UUID REFERENCES players(id) ON DELETE CASCADE,
    status VARCHAR(16) NOT NULL CHECK (status IN ('PENDING', 'ACCEPTED', 'BLOCKED')),
    created_at TIMESTAMPTZ DEFAULT NOW(),
    PRIMARY KEY (requester_id, addressee_id)
);

CREATE TABLE chat_threads (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    is_group BOOLEAN DEFAULT FALSE,
    title VARCHAR(64),
    created_by UUID REFERENCES players(id) ON DELETE SET NULL,
    created_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE TABLE chat_thread_members (
    thread_id UUID REFERENCES chat_threads(id) ON DELETE CASCADE,
    player_id UUID REFERENCES players(id) ON DELETE CASCADE,
    joined_at TIMESTAMPTZ DEFAULT NOW(),
    PRIMARY KEY (thread_id, player_id)
);

CREATE TABLE chat_messages (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    thread_id UUID REFERENCES chat_threads(id) ON DELETE CASCADE,
    sender_id UUID REFERENCES players(id) ON DELETE SET NULL,
    body TEXT NOT NULL,
    created_at TIMESTAMPTZ DEFAULT NOW()
);
CREATE INDEX idx_chat_messages_thread ON chat_messages(thread_id, created_at DESC);

CREATE TABLE store_catalog (
    sku VARCHAR(64) PRIMARY KEY,
    name VARCHAR(64) NOT NULL,
    category VARCHAR(32) NOT NULL CHECK (category IN ('OUTFIT', 'WEAPON_SKIN', 'PARACHUTE', 'ACCESSORY', 'EMOTE', 'FX', 'FRAME')),
    price_coins INT NOT NULL CHECK (price_coins >= 0),
    price_gems INT NOT NULL CHECK (price_gems >= 0),
    preview_asset_path TEXT NOT NULL,
    is_active BOOLEAN DEFAULT TRUE
);

CREATE TABLE player_inventory (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    player_id UUID REFERENCES players(id) ON DELETE CASCADE,
    item_sku VARCHAR(64) NOT NULL,
    category VARCHAR(32) NOT NULL,
    is_equipped BOOLEAN DEFAULT FALSE,
    acquired_at TIMESTAMPTZ DEFAULT NOW(),
    UNIQUE (player_id, item_sku)
);

CREATE TABLE match_history (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    map_id map_id_type NOT NULL,
    mode game_mode_type NOT NULL,
    started_at TIMESTAMPTZ NOT NULL,
    ended_at TIMESTAMPTZ NOT NULL,
    server_region VARCHAR(32) NOT NULL
);

CREATE TABLE match_participants (
    match_id UUID REFERENCES match_history(id) ON DELETE CASCADE,
    player_id UUID REFERENCES players(id) ON DELETE CASCADE,
    platform platform_type NOT NULL,
    placement INT NOT NULL,
    kills INT DEFAULT 0,
    damage INT DEFAULT 0,
    xp_earned INT DEFAULT 0,
    rank_delta INT DEFAULT 0,
    PRIMARY KEY (match_id, player_id)
);

CREATE TABLE player_reports (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    reporter_id UUID REFERENCES players(id) ON DELETE SET NULL,
    reported_id UUID REFERENCES players(id) ON DELETE CASCADE,
    match_id UUID REFERENCES match_history(id) ON DELETE SET NULL,
    reason VARCHAR(64) NOT NULL,
    details TEXT,
    status VARCHAR(16) DEFAULT 'OPEN',
    created_at TIMESTAMPTZ DEFAULT NOW()
);

CREATE TABLE anticheat_logs (
    id UUID PRIMARY KEY DEFAULT uuid_generate_v4(),
    player_id UUID REFERENCES players(id) ON DELETE CASCADE,
    match_id UUID,
    violation_type VARCHAR(64) NOT NULL,
    severity INT NOT NULL CHECK (severity BETWEEN 1 AND 10),
    payload JSONB NOT NULL,
    created_at TIMESTAMPTZ DEFAULT NOW()
);

INSERT INTO store_catalog (sku, name, category, price_coins, price_gems, preview_asset_path) VALUES
('revo_outfit_vanguard', 'REVO Vanguard Tactical Set', 'OUTFIT', 2500, 0, '/Game/Revo/Cosmetics/Outfits/Vanguard'),
('revo_outfit_desert_ops', 'REVO Desert Ghost Suit', 'OUTFIT', 3200, 0, '/Game/Revo/Cosmetics/Outfits/DesertOps'),
('revo_skin_ar_carbon', 'RV-47 Carbon Strike', 'WEAPON_SKIN', 1800, 0, '/Game/Revo/Cosmetics/Weapons/RV47_Carbon'),
('revo_chute_nova', 'REVO Nova Wing Parachute', 'PARACHUTE', 1200, 0, '/Game/Revo/Cosmetics/Parachutes/Nova'),
('revo_frame_legend', 'REVO Legend Animated Frame', 'FRAME', 5000, 0, '/Game/Revo/Cosmetics/Frames/Legend')
ON CONFLICT (sku) DO NOTHING;
