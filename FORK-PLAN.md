# Pure Maps: fork for integration, built to upstream

2026-12-19. Fork of rinigus/pure-maps, kept upstreamable. First piece: branch `dbus-navigate`.

## Why navigation hasn't been starting

This was not a Pure Maps bug. On 13 Dec, phone-fleet's `lomiri-app-launch-initial-units`
payload swapped in a cross-built liblomiri-app-launch. CMake takes the arch triplet from
`dpkg-architecture -qDEB_BUILD_MULTIARCH`, which reports the *build* machine, so the triplet
came out empty. That empty triplet leaves every click app's PATH, LD_LIBRARY_PATH and
QML2_IMPORT_PATH missing `lib/aarch64-linux-gnu`, and Pure Maps keeps its binary there.
`aa-exec` therefore failed with "pure-maps: No such file", and the dispatcher still returned 0.
userd-go only noticed when hasRoute had been silent for 15 s.

The nav patch, the lifecycle exemption and the geo: handler were all fine.

## Today's patch-on-install approach is fragile

- The QML patch is a text edit into the installed click. Any OpenStore update undoes it,
  and it changes geo: behaviour for every caller, not just linux-auto.
- userd-go sees a failure only as "no route after 15 s". A launch failure, a Pure Maps
  crash and a geocode miss all look the same.

## Shape of the fork

The fork's goal is a small, generic *external control* surface that upstream can take
as-is. It should change nothing for anyone who doesn't call it.

1. **D-Bus methods, additive.** Pure Maps already exports a D-Bus interface; userd uses its
   `hasRoute`. The fork adds:
   - `Navigate(lat, lon, label, mode)`: route, then start navigation.
   - `StopNavigation()`.
   - Signals: `RouteReady`, `RouteFailed(reason)`, `NavigationStateChanged`.

   Methods nobody calls cost nothing, so this needs no flag and is the easiest piece to upstream.
2. **Opt-in at the entry point, not by default.** Auto-route on launch happens only when the
   caller asks, for example a `--navigate` CLI argument or an explicit query key on the geo: URI.
   A plain geo: link keeps today's behaviour (a pin or search), which retires our QML patch.
3. **A build option for the rest.** Car-specific behaviour (no confirm dialogs, keep-awake
   under linux-auto) goes behind a CMake option, `-DPM_EXTERNAL_CONTROL=OFF` by default. The
   default build stays byte-for-byte upstream behaviour.
4. **Packaging.** Ship our own click (a fork of jonnius's packaging), pinned in phone-fleet,
   until upstream merges. Upstream PRs go in the order 1 → 2 → 3, smallest first.

## Robustness on the linux-auto side

These need no fork:

- userd-go launches Pure Maps, then waits on `NameOwnerChanged` for the Pure Maps bus name
  instead of blind polling. If the name hasn't appeared within N s, that is reported as a
  launch failure, distinct from a route failure. Once the fork lands, it switches to
  `Navigate()` plus the `RouteFailed` signal.
- The head unit shows the actual reason instead of a silent nothing.
- A fleet canary: after any app-launch payload or OTA, `lomiri-url-dispatcher` a geo: test
  URI and assert that Pure Maps' bus name appears. That would have caught the 13 Dec
  regression the same day.
