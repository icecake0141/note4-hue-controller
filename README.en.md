# note4-hue — An e-paper remote for Philips Hue

[日本語](README.md) · **English**

Control your lights with three buttons. Select a light and tap the front button to turn it on or off. Hold the same button to adjust the brightness. When the remote goes to sleep, it leaves an English vocabulary card on the screen.

![A walkthrough of dimming Lamp B, picking a color, sleeping with a flashcard and waking the remote.](docs/tour.en.gif)

*The diagrams use made-up names and values to illustrate the controls. The device interface is in Japanese.*

## Try it in your browser

**Save [demo.html](demo.html) and open it in a browser.** On GitHub, open the file and use the download button in the upper right. Select **English** for English instructions. This single file runs offline without an account or device.

1. Select **Hold ●**, then tap ▲ twice. Lamp B goes from 50% to 70%. [See the steps as a still image](docs/controls.en.svg)
2. Select **Hold ▲** for white tones, then again for colors. Choose with ▲ or ▼ and tap ● to see the light change below the device.
3. Open **Scenes**, select 夕暮れ (Sunset) and tap ● to change all three lights in Room A. Browse **Flashcards**, then select **▲ + ▼ Sleep** to keep a card on screen. Tap ▼ to wake.

Hold a device button for about 0.8 seconds or use the one-click hold controls. On a keyboard, use ↑, ↓ and Enter. Add Shift for a long press.

![Top row from left to right shows the light list, dimmer and white tones. Bottom row shows colors, scenes and a flashcard.](docs/screens.png)

The demo simulates six lights and three flashcards. It never contacts real lights. Pronunciation requires a local English voice. Settings and automatic sleep are omitted. The sections below describe the physical remote. The repository excludes flashable firmware, connection settings and audio files.

### Customize the light list

Open **Choose lights** and select one to six simulated lights. Try keeping only B and C. Click ↑ beside C to put it first, rename it “Reading” and choose **Apply**. The list now starts with Reading, Light B and All off. Use fictional labels. Resetting or reloading the page restores the defaults.

## Windows setup

![The Windows practice screen shows Light C in second place with a custom display label.](docs/wizard.png)

In the device development version, the PC discovers the Hue Bridge. Press the physical link button for first-time registration. Select lights on the left, then set their order and labels on the right. Choose 確認へ (review) before saving the list for the firmware build.

The screenshot shows fictional lights in practice mode. The browser demo lets you try selection and ordering offline. The Windows connection tool and personalized profiles are excluded from this repository. The new V2 configuration has passed a firmware build. Testing on the device is pending.

## Hardware

The remote uses the **monochrome ZECTRIX NOTE4 Developer Kit**. The display, buttons, speaker and rechargeable battery are built in. Assembly requires no soldering or external circuitry.

![The NOTE4 sends commands over Wi-Fi to a Hue Bridge, which controls the lights.](docs/network.en.svg)

| Component | What it does |
| --- | --- |
| 4.2-inch monochrome e-paper display (400 × 300 pixels) | Shows light status and vocabulary cards. E-paper holds the last image without continuous refresh, so you can read a card while the remote sleeps. |
| Front button ● and side buttons ▲ and ▼ | Move through menus, select items and access additional controls with a long press. |
| ESP32-S3 N16R8 | Reads the buttons, draws the screen and handles Wi-Fi. The 16 MB of flash stores the program and audio. The 8 MB of external RAM (PSRAM) provides working space for tasks such as drawing the next screen. |
| Built-in speaker | Plays button sounds and word pronunciations. You can mute it. |
| Rechargeable battery and USB Type-C port | The battery lets you carry the remote around. USB provides charging and a connection to a PC. |

**For lighting control**, you need a Philips Hue Bridge, lights paired with it and a Wi-Fi network that lets the NOTE4 reach the Bridge. After setup, the remote sends commands directly to the Bridge over your home network. Routine lighting controls work without a PC or cloud service.

This project targets the [monochrome NOTE4 Developer Kit](https://wiki.zectrix.com/en/software/note4-development-guide). The [four-color NOTE4C](https://wiki.zectrix.com/en/hardware/note4c/quick-start) uses a different panel and refresh process. The two models require different display firmware.

## Using the physical remote

![Use the two side buttons to navigate and dim lights. Tap the front button to toggle a light or hold it for the dimmer.](docs/hardware.en.png)

| Task | Controls |
| --- | --- |
| Switch one light on or off | Use ▲ or ▼ to select a light, then tap ●. |
| Adjust brightness | Hold ● to open the dimmer. Each tap of ▲ or ▼ changes brightness by 10 percentage points. Hold ● to return to the list. |
| Choose a shade of white | From the dimmer, hold ▲. Use ▲ or ▼ to choose one of seven color temperatures, then tap ● to apply. |
| Choose a color | For a color-capable light, hold ▲ again on the white temperature screen. Choose one of six colors and tap ● to apply. |
| Control a room or zone | Select the room or zone and hold ●. Adjust the brightness or recall a scene, a lighting preset saved on the Bridge. |
| Review English vocabulary | Open 単語帳 (flashcards). Press ▲ for the previous card, ▼ for the next or ● to hear the word. The 100 cards include definitions, example sentences and Japanese translations. |
| Mute or unmute | Hold ▼ on the main list. |

### Which lights does “All off” affect?

The command applies to the one to six lights in the list. If any were on at the last update, the menu offers “All off.” If all were off, it offers “All on.” The command is unavailable while any light’s state is unknown. Tapping ● sends commands one at a time without asking for confirmation. If the connection drops, some lights may stay in their previous state.

Rooms, zones and scenes follow the groups on the Bridge. They may affect lights you removed from the list.

### Sleep and wake

Leave the remote idle or hold ▲ and ▼ together for about one second and release them. The same card stays visible throughout sleep. Press ● or ▼ to wake the remote. The battery percentage is an estimate based on voltage.

## Try the single-light controls on a PC

The text demo simulates six lights. You can switch individual lights on and off, dim them and select shades of white or colors. It needs no account or hardware, makes no network requests and writes nothing to a device.

With Zig 0.14.1 available as `zig`, run these commands in Windows PowerShell from the repository root.

```powershell
zig cc -std=c11 src/ui.c src/buttons.c src/demo.c -o demo.exe
.\demo.exe
```

**Type `fFuu` and press Enter.** The first light turns on, the dimmer opens and brightness rises from 50% to 70%.

| Key | Action |
| --- | --- |
| `u` / `d` | Tap ▲ / ▼ |
| `f` / `F` | Tap / hold ● |
| `U` | Hold ▲ |
| `q` | Quit |

## Explore the code

[Button handling](src/buttons.c) filters out contact bounce and distinguishes taps from long presses. [Menu logic](src/ui.c) uses the current screen and input to choose the next screen or lighting command. The [demo](src/demo.c) applies those commands to simulated lights.

The [tests](src/check.c) cover button handling, group commands, scene selection and drawing vocabulary cards without repeats.

```powershell
zig cc -std=c11 src/ui.c src/buttons.c src/check.c -o check.exe
.\check.exe
```

A successful run prints `Checks passed`.
