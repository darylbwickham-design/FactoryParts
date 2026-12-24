# Outpost example provider

Build OutpostExample as a separate developer plugin with Factory Parts 0.4.1, Factory Outpost 0.10.1 and SML 3.12.1. The developer archive includes compiled plugins under `Compiled` with their matching crash symbols. Use `-FactoryCampaign=OutpostExample` in a dedicated fresh profile to select the provider. You can also add `-OutpostExample` to a fresh vanilla profile to opt into the two sample orders.

In a test world use the host progression editor to select `sample.workshop`. Build the HUB, bring one Iron Plate and deliver `sample.plate`. The event handler reads the first pad in world coordinates and registers a saveable demonstration fixture on that pad. The catalogue contributes a copper swatch variant of the shared collar. Apply the building profile to restrict pad one to the example fixture. The remaining pads inherit their ordinary settings.

After the first delivery, `sample.motion` accepts two Iron Plates at a Rift and requests an existing movement. Project Assembly payment, unlocks and the native phase remain governed by the base game.

The example registers its orders in the world plan and materializes an Outpost profile from the resolved track. The editor commandlet extends a separate fixture to nine shipments with eight motion choices and one ending, checks saved actor identity and exercises the same settings transaction used by players.

In `/outpost settings`, export the world profile to see the available field values. `FactoryOutpost.Buildings.Rules` holds the facilities, physical inlet overrides, pad restrictions and construction bills. `FactoryOutpost.Progression.Rules` holds milestone tiers, custom orders and native phase bills. Edit the JSON value for a section, stage the value and preview the draft. An empty array restores inherited rules when the current site, refunds and paid progression permit it.

Build the plugins under `Optional` separately and include only the examples whose features you want. Add `-OutpostExample` to opt into their registrations.

- FactoryExampleIndustry registers Drawn Rod for the powered Workshop Press. The copy of the recipe has a permanent Industry ID and leaves the stock Iron Rod recipe available.
- FactoryExampleDiscovery registers four Wire for a native Somersloop discovery when `/anomalies rewards-on` is enabled. The game still owns pickup identity and scanner access.
- FactoryExampleSound binds `sample.plate` to the authored stop cue. The subscriber observes a committed order through Factory Parts and follows local volume and mute settings.

## Blueprint equivalent

1. On authority obtain the Outpost World State. Register a provider with ID `sample` and API version 1.
2. Create an Outpost Profile data asset with ID `sample.workshop`. Set its Orders array to one entry with ID `sample.plate`, Deliver At Hub enabled and one Iron Plate in Cost. Register Profile under `sample`. Surface the returned errors before applying the profile.
3. Bind an event to On Order Committed. For the matching ID call Get Sockets with the event's Site ID. Check the return value and array length, then read the first Local Transform. The returned transform is already in world space.
4. On reload use Get Completed Orders to rebuild the display. Avoid issuing a second reward during reload.
