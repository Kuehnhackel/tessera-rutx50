# Changelog

## 0.2.3
- Networks with a long name (from about 17 letters) show their band, lock and signal in the list, and can be chosen.

## 0.2.2
- In a low tile two short keys stand side by side, so "4. Add" of the Wi-Fi tile and the router's restart no longer go
  missing at two rows.

## 0.2.1
- Each tile says in the editor how large it is best and how small it may be, and the README has a table of the sizes.

## 0.2.0
- The list of found networks shows the band, a lock and how strong each network is, instead of one long text.
- What the router says after searching, saving or connecting is in the screen's language.
- **Mobile network** also shows the operator, whether the SIM is roaming now, and how much of the data limit is used.
- **Connection** also shows whether Wi-Fi and mobile each reach the internet, and how many devices are connected.

## 0.1.1
- A dot beside the internet and the signal values says how good they are, in green, amber or red. The values themselves
  keep the screen's ink, so they read in the light look too.

## 0.1.0
- The first version: four tiles for a Teltonika RUTX50 in Home Assistant: connection, Wi-Fi with a
  keyboard for the password, mobile network, and access from outside with the restart.
- Roaming, access from outside, removing a network and the restart ask before they do anything.
- It needs the Home Assistant integration Teltonika Control (https://github.com/BetaHydri/teltonika-control-ha).
