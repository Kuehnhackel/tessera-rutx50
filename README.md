# RUTX50 router

> **Needed first:** the Home Assistant integration [Teltonika Control](https://github.com/BetaHydri/teltonika-control-ha)
> by BetaHydri, installed and connected to your router. Every value, list and key comes from it. Without it the tiles
> stay empty.

*[Deutsch](README.de.md)*

A Tessera plugin for the router in a camper: four tidy tiles for what a router offers in Home Assistant. Made for a
Teltonika RUTX50 on a 10-inch screen with an ESP32-P4.

| Tile | What it shows and does |
|---|---|
| **Connection** | Active uplink, internet, connected Wi-Fi, its signal, hotspot login, internet over Wi-Fi and over mobile, connected devices. Choose the priority, start a hotspot login. |
| **Wi-Fi** | A new network in four steps: search, choose from a list with band, lock and signal strength, type the password on the screen, add. Connect to or remove saved networks. |
| **Mobile network** | Operator, network, band, RSRP and SINR (with a green, amber or red dot), data used today and this month, the data limit used, roaming now. Choose the SIM slot, switch roaming. |
| **Access from outside** | Allow or block HTTP, HTTPS and SSH from the internet, restart the router. |

Roaming, access from outside, removing a network and the restart ask first.

![The Wi-Fi page](https://raw.githubusercontent.com/Kuehnhackel/tessera-rutx50/main/docs/wlan.png)

![The mobile page](https://raw.githubusercontent.com/Kuehnhackel/tessera-rutx50/main/docs/mobilfunk.png)

| Choosing a network | It asks first | The keyboard |
|---|---|---|
| ![Choosing a network](https://raw.githubusercontent.com/Kuehnhackel/tessera-rutx50/main/docs/netz-waehlen.png) | ![It asks first](https://raw.githubusercontent.com/Kuehnhackel/tessera-rutx50/main/docs/rueckfrage.png) | ![The keyboard](https://raw.githubusercontent.com/Kuehnhackel/tessera-rutx50/main/docs/tastatur.png) |

Drawn by the rules of the plugin, in the pixels of a 10.1-inch CrowPanel (German).

## Set up

1. In Home Assistant, install [Teltonika Control](https://github.com/BetaHydri/teltonika-control-ha) first: add it to HACS as a
   custom repository (type Integration), install it and restart Home Assistant. Then connect your router under Settings,
   Devices & services, Add integration.
2. In the Tessera app, add the plugin to your screen: Plugins, then the link of this GitHub repository. The screen is
   built once.
3. Make two pages (a grid of 5 x 5, lying down):

   | Page | Left | Right |
   |---|---|---|
   | Wi-Fi | **Connection**, 2 x 5 | **Wi-Fi**, 3 x 5 |
   | Mobile | **Mobile network**, 3 x 5 | **Access from outside**, 2 x 5 |

4. If your router is called "Router RUTX50" in a German Home Assistant, everything is filled in. Otherwise choose the
   entities in each tile's inspector, or use **Fill from a device**. What you leave empty is left out.
5. Allow the screen to perform actions in Home Assistant (ESPHome, the device, Configure) when that is not on yet.

## How large the tiles should be

Columns × rows on a 10-inch screen with a 5 × 5 grid:

| Tile | Best | At least, with nothing left out |
|---|---|---|
| **Connection** | 2 × 5 | 2 × 4 |
| **Wi-Fi** | 3 × 5 | 3 × 3 or 2 × 4 |
| **Mobile network** | 3 × 5 | 3 × 3 or 2 × 4 |
| **Access from outside** | 2 × 5 | 2 × 2 |

From 3 columns on, the two sections of Wi-Fi and Mobile network stand side by side, else one under the other. In a
smaller tile headings go first, then short keys move side by side, then values go, and keys last. Wi-Fi with 2 rows
needs at least 3 columns, or it loses keys. On smaller screens the
tiles need more of the grid, best the whole page.

## Good to know

- **Tried on:** a CrowPanel Advanced 10.1" (ESP32-P4), with the tiles Wi-Fi and Mobile network. The 4-inch Guition and
  the CYD were checked only on Tessera's bench, not on the device.
- **Data limit** shows when a data limit is on in the router, else it says "No limit". From 80 % its dot is amber, from
  95 % red.
- **Internet over Wi-Fi and over mobile** come from the router's failover. Without it they say "–".
- **Connected devices** counts every device with an address from the router, on a cable too. Only those on the Wi-Fi:
  choose the sensor "Wi-Fi clients" on the tile instead, and the other band's as the second.
- **Start hotspot login** opens the router for 10 minutes. How long (up to 30) is an option of the Connection tile.
- **Password:** the tile says only whether one is set, never which. What you type shows as dots; the eye shows it. The
  screen forgets it when the keyboard closes. Teltonika Control keeps it in memory only and shows a mask in Home
  Assistant, so it is not in the history.
- **An open network:** leave the password empty. When one is still set, open the keyboard and tap **Take over** with
  nothing typed.
- **Keys that do nothing:** the integration's router user needs the right to write. Which ones is in the guide of
  [Teltonika Control](https://github.com/BetaHydri/teltonika-control-ha#router-user-and-permissions).

## About this plugin

Made in my free time and shared for free under the [MIT license](LICENSE), without warranty or promised support. It is
not affiliated with Teltonika or Teltonika Control.
