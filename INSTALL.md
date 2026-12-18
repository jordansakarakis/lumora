# Installing Lumora

## Windows

1. Unzip `Lumora-Windows.zip`.
2. Copy the **Lumora.vst3** folder into `C:\Program Files\Common Files\VST3\`.
3. In FL Studio, open **Options > Manage plugins** and click **Find installed plugins**.
4. Put Lumora on your melody's Mixer track: click an empty effect slot and choose **Lumora**.

Want to try it without FL? Double-click `Lumora.exe`. If Windows shows "Windows protected your PC", click **More info > Run anyway**. That happens because the app isn't signed with a paid certificate.

## Mac

1. Unzip `Lumora-Mac.zip`.
2. Copy **Lumora.vst3** into `~/Library/Audio/Plug-Ins/VST3/` and **Lumora.component** into `~/Library/Audio/Plug-Ins/Components/`.
   (In Finder press Cmd+Shift+G and paste the path.)
3. macOS blocks plugins downloaded from the internet that aren't notarized. Open Terminal and paste:

   ```
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Lumora.vst3 ~/Library/Audio/Plug-Ins/Components/Lumora.component
   ```

4. In FL Studio, open **Options > Manage plugins**, click **Find installed plugins**, then add Lumora to a Mixer slot.

## Using it

- Pick a preset at the top, then turn **VIBE** to push every active module harder or softer. At 50%, the modules run as set.
- Click the round power button on a module to switch it on or off.
- **Grains** turns your melody into a cloud. **Haunt** sends some grains to the dark harmony picked in the Grains header. **FREEZE** holds the last few seconds so you can play over them.
- **Abyss** tails can last up to 30 seconds. Lower **Decay** if things get muddy.
- Double-click any knob to reset it.
