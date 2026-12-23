# CrazySailorsDuel — Active Sprint & Cycle State
- **Active Sprint:** Sprint 2 / Pillar 2 — Captain Timed Reflect, Fixed Kegs & Overboard Loop
- **Active Task:** Sub-Pillar 2.1 (Captain Timed Reflect +20% Rally) — **100% PIE VERIFIED (4/4 Green on 2-Client Listen Server) & Gate 3 Complete** -> Ready to commit & merge `feat/sp2.1-captain-reflect` into `main`, then launch **Sub-Pillar 2.2 (Shipwright 3 Fixed Kegs/Team)**.
- **Engine:** Unreal Engine 5.9.0 (FPP C++ Smart Hybrid + Server-Authoritative Multiplayer)
- **Last Completed:**
  - Sprint 0 & Sprint 1 100% CLOSED, Merged to `main` (`8ce4bab`), & 12-File C++ Walkthrough 4/4 Completed (Dec 22, 2026).
  - **Sub-Pillar 2.1 (Captain Timed Reflect +20% Rally — Dec 22–23, 2026):** `UCaptainReflectComponent` + `ACannonballProjectile::ReflectProjectile` (+20% speed/damage up to 5 stacks, `SetOwner(nullptr)`, `ClearMoveIgnoreActors()`, `[-5, 10]` pitch clamp, `ABroadsideCannon::OwnerShip` hit routing, friendly sailor guard, `1.15x` rally scale) + `WBP_PlaytestHUD` Captain-only Reflect Pill -> **4/4 2-Client Listen Server PIE Verified** (`Outer: 100 -> 58 -> 16 -> 0` exact `42` damage = `35 * 1.20`, Core leak, synced on Server + Client).
- **Next Up:**
  1. Commit & merge `feat/sp2.1-captain-reflect` -> `main`.
  2. Launch **Sub-Pillar 2.2 (Shipwright 3 Fixed Kegs/Team)** under Workflow v2.1 (Step 0 Cold Start -> Gate 1 Architecture Lock -> Gate 2 Core C++ -> Step 3 HUD Hook -> Step 4 PIE -> Gate 3 Merge).
  3. **Sub-Pillar 2.3 (Overboard / BlastStun + 7s AutoLadderReturn)**.
- **Current Blockers:** None (Sprint 4 will wire `Server_RequestSwapTeam`/`Role` to a Valorant-style Pre-Match UI Lobby; optional 3D incoming cannonball trajectory telegraph parked for polish).
