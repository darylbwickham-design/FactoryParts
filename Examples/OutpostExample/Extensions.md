# Extending the example

The sample uses Factory Parts and Factory Outpost. The three optional examples below belong in a provider with dependencies on the corresponding feature.

| Capability | Example input | Connection |
|---|---|---|
| Industry | An item recipe using one Iron Ingot and yielding one Iron Rod | Define a stable recipe ID and select a compatible, reachable producer. Register the recipe through your own schematic so it follows the normal unlock. Keep the stock recipe and its producers. |
| Anomalies | Two plates for a new discoverable pickup class | Register a unique discovery ID, the exact pickup class and an optional preview and reward. The world service tracks the native pickup GUID and retains unsettled reward balances. |
| Sounds | A short chime for the plate delivery | Register a cue under the committed event ID with a default locale entry and, if needed, locale-specific assets. Publish a new transaction GUID only on success. A reload restores the order state through the getter. |

Use the runtime headers for units and the game build requirements in each descriptor. Pass the hit actor's mount interface or mount component into the preview. On the server, acquire the seat hold immediately before construction and cancel it on failure. Mount transforms are in centimetres. Input and output recipe quantities are item counts. Cue cooldowns are in seconds and gain is a linear multiplier.
