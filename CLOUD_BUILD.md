# REVO cloud build setup

This project is prepared for a cloud build. You do **not** need to install Unreal Engine on your own PC to use a managed Unreal build service.

## Recommended first service: Unreal Cloud

Unreal Cloud currently advertises Windows 64-bit, Linux and Android builds. iOS/macOS builds are not available on its current platform list. The service connects to GitHub through its own GitHub App and performs compile/cook/package jobs on managed cloud workers.

### One-time account connection (requires repository-owner approval)

1. Create an account at https://app.unrealcloud.io/ and create an organization/project.
2. Open the project Settings and choose **Connect GitHub**.
3. Install the Unreal Cloud GitHub App for the `rafathamed` account. Grant access only to `REVO-BattleRoyale` rather than all repositories.
4. Return to Unreal Cloud and select `rafathamed/REVO-BattleRoyale`.
5. Open the Presets tab and create a **Windows 64-bit** preset for branch `main`, using Unreal Engine `5.4` if that version is offered. Start with a manual trigger (`None`) so each build is deliberate and build-minute usage is controlled.
6. Trigger the first Windows Development build manually. Inspect the logs before adding automatic builds.
7. Add a separate **Android** preset after the Windows build compiles. Use Development for the first package; configure secure signing separately before a store release.
8. A **Linux** preset can be added for the dedicated-server target once the server map, launch arguments, and container configuration are ready.

### Build settings and limits to know

- Project file: `ue5-client/RevoBR.uproject`.
- Current engine association: `5.4`. Select the same version in the cloud preset when offered; if it is unavailable, stop and review engine compatibility before selecting another version.
- Current Android package ID: `com.revo.battleroyale`.
- The current Android target SDK in `Config/DefaultEngine.ini` is 34. Google Play requires API 36 or higher for new apps and updates from 31 August 2026, so the Android release configuration must be upgraded and tested before any Play submission.
- The cloud provider currently states that build artifacts are retained for 30 days. Download passing artifacts before expiry.
- Its current Standard pricing page lists USD $20 per seat/month with 120 build minutes, 5 GB storage and one concurrent build included; extra compute, storage and concurrency are billed separately. Verify current pricing in the provider dashboard before subscribing or enabling automatic builds.

## Why the first build is not the finished game

The repository contains C++ gameplay foundations but still lacks original Unreal map packages, meshes, textures, skeletal meshes, animation blueprints, UI/UMG assets, sound/VFX content and the in-game LiveKit native client. A successful cloud compile/package at this stage is a source/build validation artifact, not yet a complete playable battle-royale release.

## iOS build path

The current Unreal Cloud platform list does not include iOS. A signed IPA requires a macOS build environment with a compatible Xcode version, Apple signing certificate and provisioning profile. Keep signing credentials out of Git; add them only through a protected secret/keychain mechanism on the selected macOS build service.

## GitHub Actions status

The existing `.github/workflows/backend-ci.yml` independently tests the Node.js backend with PostgreSQL and Redis. Its last verified run passed TypeScript compilation, health check and the cross-platform identity/room E2E flow. Unreal packaging is a separate pipeline because standard GitHub-hosted runners do not include the licensed Unreal Engine toolchain.
