# Unreal Engine client

Open `RevoBR.uproject` using Unreal Engine **5.4+**. Unreal can generate IDE files and compile the `RevoBR` module; Game, Editor and Server targets are declared.

## Current limitation
The archive contains C++ gameplay foundations but no original map packages, skeletal meshes, animation blueprints, weapon/vehicle meshes, materials, audio, VFX, UMG assets, input assets or LiveKit native plugin. The initial map points to the engine entry map until the real REVO maps are authored and added.

## Windows
Install Unreal Engine 5.4+, Visual Studio 2022 and the C++ game development workload. Generate project files from `RevoBR.uproject`, open the Editor target and compile. Then create `/Game/Revo/Maps/REVO_Lobby`, `REVO_ISLAND`, `REVO_CITY` and `REVO_DESERT`, plus the required game assets and Blueprints.

Example Windows package command (run on a machine with Unreal Engine installed):
```powershell
& "$Env:UE_ROOT\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun `
  -project="$PWD\RevoBR.uproject" -noP4 -platform=Win64 `
  -clientconfig=Shipping -build -cook -stage -pak -archive `
  -archivedirectory="$PWD\Builds\Windows"
```

## Android
Install the Android SDK/NDK versions supported by the selected Unreal release, accept SDK licenses, configure the Android settings and signing keystore outside source control:
```powershell
& "$Env:UE_ROOT\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun `
  -project="$PWD\RevoBR.uproject" -noP4 -platform=Android `
  -clientconfig=Shipping -build -cook -stage -pak -archive `
  -archivedirectory="$PWD\Builds\Android"
```

The package identifier is `com.revo.battleroyale`; the microphone, audio, Bluetooth-connect and internet permissions are configured in `Config/DefaultEngine.ini`. Confirm SDK/NDK and target-SDK compatibility with the exact Unreal version before release.

## iOS
Signed iOS packaging requires macOS, compatible Xcode, an Apple signing certificate and provisioning profile. Configure signing in Unreal/Xcode and run the iOS BuildCookRun pipeline on the Mac; a Windows GitHub-hosted runner cannot produce a signed IPA.

## Dedicated server and voice
The C++ Server target is a starting point; production server images still require real map assets and a tested Agones deployment. The backend issues LiveKit tokens, but the C++ voice bridge is only an interface foundation: integrate the LiveKit native SDK/plugin for each target platform before enabling in-game voice.