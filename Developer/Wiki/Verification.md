[Home](Home) · [Evidence and build instructions](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Developer/Verification.md)

## What passed

The pinned Parts and independent PartsLab modules compiled and linked for Win64 Editor and Steam Shipping using generated build actions and SDK dependency libraries. The full SDK rebuild was stopped. An isolated editor run mounted SML and FactoryParts only. A separate PartsLab commandlet used the real SML registry in a transient world. It registered the lab schematic and discovered both recipes and three referenced item classes. It checked every descriptor, all 492 aliases, presentation, positive stack sizes, invalid quantities and IDs, plus the consumer's JSON DataTable. The cook produced matching exports for all 1,087 assets on Windows and WindowsServer. IoStore and the private six-entry Windows package passed validation.

No public package or game install was made. Editor tests cannot prove the normal game-world loading sequence, HUD, belts, saves, multiplayer, Epic, server execution or Vulkan rendering.

## Run the checks

Follow the [PowerShell staging guide](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Developer/Verification.md). Run `node Tools/verify.cjs` in a source checkout. With both modules built in the matching private stage, run `./Tools/probe.ps1 -Mode PartsLab -Engine $Engine`. Expect `PASS items=532 aliases=492 schematics=1 recipes=2 registeredItems=3`. Check the commandlet exit code and current report timestamp. A missing item points to version or namespace, missing artwork to a partial cook or stale mount, and an absent recipe to the unlock, schematic or root module. Check dependencies and first load errors before testing saves.

## Live acceptance

1. In a disposable SML plus Parts world, verify ordinary onboarding, milestones, production and build menus. Expect no new Lab recipes or campaign. Compare with the stock game.
2. In a second profile with PartsLab enabled, buy Parts Lab in tier 1 for one Iron Rod. Supply six more rods to a Constructor. Expect two Iron Billets. Belt those into a second Constructor and check one Gear after eight seconds at 100% clock.
3. Inspect names, icons and conveyor meshes. Save with stock in storage. Reload, confirm the same inventory and gates, then join with a matching client. Use a separate fluid-capable consumer to test pipes. Measure startup time and residency because native descriptor defaults hold presentation assets.

[Source and package verification](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Tools/verify.cjs) · [Probe](https://github.com/darylbwickham-design/FactoryParts/blob/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Tools/probe.ps1) · [Consumer](https://github.com/darylbwickham-design/FactoryParts/tree/156dea5f0d7e3e5a09602a90f57daeec53f1bca4/Developer/PartsLab)
