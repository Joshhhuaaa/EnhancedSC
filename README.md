
<img width="1440" height="480" alt="Enhanced SC Logo" src="https://github.com/user-attachments/assets/6af39e6a-6238-40bc-bc27-a84d1b428674"/>
A major patch for the original Splinter Cell, fixing bugs and adding gameplay improvements.

For a full list of patch notes, refer to the [Patch Notes](PatchNotes.md) page.

[![Discord](https://img.shields.io/discord/1371978442194817254?color=%237289DA&label=Members&logo=discord&logoColor=white)](https://discord.gg/k6mZJcfjSh)

If you'd like to donate, all contributions are appreciated.
<div align="left">
  <a href="https://www.paypal.com/donate/?hosted_button_id=UB67N4GNTCEZ6">
    <img src="https://github.com/user-attachments/assets/6a8878e8-3ae8-48e5-8d2a-ae367c71df10" width="256" alt="PayPal" />
  </a>
</div>

## Installation
The latest version of Enhanced SC can be found in the [Releases](https://github.com/Joshhhuaaa/EnhancedSC/releases) page. Please note that saves from Enhanced SC are not compatible with the original version of the game.

### Game Setup
- After downloading Enhanced SC, extract the contents to your Splinter Cell directory and overwrite all existing files when prompted.
- You can adjust additional settings in the Enhanced tab within the in-game settings.

> [!WARNING]
> On the latest GOG release, `SplinterCellUser.ini` and `SplinterCellSettings.ini` are set to read-only in the `System` folder. You must make them writable, or the patch will not work correctly.

> [!NOTE]
> Your original saves will not be deleted, but they will appear as missing. Enhanced intentionally hides them because they aren't compatible with this version.

## Linux / Steam Deck Installation
**This section is intended for Linux only, and should be skipped if installing on Windows.**

Enhanced SC won't load without a DLL override in your Wine prefix.

To add the DLL override in Steam, right-click the game in the library and select `Properties`.

In the General tab, add the following to the launch options:
```
WINEDLLOVERRIDES="winmm,d3d8,dsound=n,b" %command%
```

In the Compatibility tab, check `Force the use of a specific Steam Play compatibility tool` and select `Proton 10.0-1`. Other versions may work, but this one has been tested.

<img src="https://github.com/user-attachments/assets/b133d6f4-e2c9-48ba-8f71-d96817baa145" width="640"/>

For more detailed instructions on how to override a DLL, refer to this [guide](https://cookieplmonster.github.io/setup-instructions/#proton-wine).

> [!NOTE]
> If you're playing on a Steam Deck, use the default template **Gamepad With Joystick Trackpad**, as the patch includes controller support and no additional setup is required.
>
> <img src="https://github.com/user-attachments/assets/c192014d-327b-4f5a-86fb-5750cbef8132" width="640"/>
>
> You can manually save in the pause menu or use the checkpoint system. Optionally, you can modify this layout to assign Quick Save (F5) and Quick Load (F8) to the rear grip buttons or either trackpad.

## Uninstallation
To manually remove Enhanced SC from your game installation, navigate to the `System` folder and delete:
- The `Enhanced` and `plugins` folders
- `Enhanced.ini`, `d3d8.dll`, `winmm.dll`, `dsound.dll`, and `dsoal-aldrv.dll`

UnrealEd and reDARE don't affect the game and can be left in place. To remove them as well, delete `UnrealEd.exe` and `reDARE.exe`.

## Mission Statistics
Mission Statistics can be viewed while playing a mission by pressing `Tab` on keyboard or upon completing a mission.

The Mission Statistics key can be rebound in the Controls tab in Settings. Controllers use the `Back` button to view Mission Statistics.

Mission Statistics feature two rating systems: Ghost and Stealth. Ghost penalizes unnecessary knockouts, while Stealth allows knockouts as long as the player remains undetected.

| Statistic                     | Ghost Penalty | Stealth Penalty |
|-------------------------------|---------------|------------------
| Times Identified as Intruder  | -15%          | -15%            |
| Bodies Found                  | -15%          | -15%            |
| Alarms Triggered              | -20%          | -20%            |
| Enemies Knocked Out           | -5%           | -0%             |
| Enemies Killed                | -10%          | -10%            |
| Civilians Knocked Out         | -5%           | -0%             |
| Civilians Killed              | -30%          | -30%            |
| Locks Destroyed               | -2%           | -2%             |

### Notes
- All missions can be completed with a 100% rating.
- NPCs involved in a forced action sequence do not penalize you for being seen, knocked out, or found.
- If an NPC must be taken out and can be done stealthily, you must remain undetected and hide the body.
- NPCs who carry required data such as door codes in their satchel will not penalize you for knocking them out. You are not expected to remember codes from previous playthroughs.

## <img width="32" height="32" alt="UnrealEd" src="https://github.com/user-attachments/assets/826f7570-2712-4766-ba12-ce1646f6fbd5"/> UnrealEd
Enhanced SC includes a rebuilt UnrealEd, which allows you to create custom maps or edit any of the game's content. To open it, run `UnrealEd.exe` located in the `System` folder.

<img width="2560" height="1410" alt="UnrealEd" src="https://github.com/user-attachments/assets/13d46520-b396-4b6a-98c0-30fe80a40d78"/>

## <img width="32" height="32" alt="reDARE" src="https://github.com/user-attachments/assets/516a1811-613a-4fa1-b255-5ef6c5c5e545"/> reDARE
Enhanced SC includes [reDARE](https://github.com/Joshhhuaaa/reDARE), a sound editor for Splinter Cell's DARE audio engine. It allows you to browse, play, and extract the game's sounds, as well as build or edit sound banks for custom maps.

- Run `reDARE.exe` located in the `System` folder, or press the Sound Editor button in the UnrealEd toolbar.
- reDARE automatically finds the game's sounds in the `Sounds` folder.

<img width="2560" height="1410" alt="reDARE" src="https://github.com/user-attachments/assets/78d419f4-8976-49ba-8d21-500d39970304"/>

For more information, refer to the [reDARE](https://github.com/Joshhhuaaa/reDARE) page.

## Language Pack
The Steam version of Splinter Cell only includes English and French by default. The original release of the game included English, French, Italian, German, and Spanish. If you would like to play in a missing language, download the language pack below.

- Download [Language Pack](https://drive.usercontent.google.com/download?id=1BNKBA8SiK611fz_Ypj_j6DVSsLYEFTs2)
- After downloading the language pack, extract the contents to your Splinter Cell directory and overwrite all existing files when prompted.
- To change the language, open `SplinterCell.ini` in the System folder and modify the `Language=int` line to the code for your desired language:

| Language Code | Language                | Game Text | Enhanced Text | Audio | Subtitles | Loading Screens |
|---------------|-------------------------|:---------:|:-------------:|:-----:|:---------:|:---------------:|
| int           | English / International | ✅        | ✅            | ✅    | ✅        | ✅            |
| fra           | French                  | ✅        | ✅            | ✅    | ⚠️        | ✅            |
| deu           | German                  | ✅        | ✅            | ✅    | ⚠️        | ✅            |
| ita           | Italian                 | ✅        | ✅            | ✅    | ⚠️        | ✅            |
| esp           | Spanish                 | ✅        | ✅            | ✅    | ✅        | ✅            |
| pol           | Polish                  | ✅        | ✅            | ❌    | ✅        | ⚠️            |
| rus           | Russian                 | ✅        | ✅            | ✅    | ⚠️        | ⚠️            |

- Languages without audio use the English voices. Severonickel and Nuclear Power Plant only have English audio support.
- ⚠️ means partially translated, and help from volunteers is needed to complete it.

> [!NOTE]
> The following languages can also be used once they are translated: Brazilian Portuguese (`bra`), Bulgarian (`bul`), Simplified Chinese (`chn`), Croatian (`hrv`), Czech (`cze`), Danish (`dan`), Finnish (`fin`), Greek (`gre`), Hungarian (`hun`), Japanese (`jpn`), Korean (`kor`), Norwegian (`nor`), Portuguese (`por`), Romanian (`ron`), Serbian (`srp`), Turkish (`tur`), and Ukrainian (`ukr`).
>
> If you would like to help translate Enhanced SC or add subtitles for your language, reach out on [Discord](https://discord.gg/k6mZJcfjSh) or in [GitHub Discussions](https://github.com/Joshhhuaaa/EnhancedSC/discussions).

## PlayStation 3 HD Textures for Enhanced SC
Enhanced SC includes an improved character texture package that replaces the original PS3 `ETexCharacter.utx`. It also uses the `System\Enhanced\Textures` directory to override the original texture packages without overwriting them. This download has been specifically made to be used with Enhanced SC.

- Download [Enhanced SC PS3 Textures](https://drive.usercontent.google.com/uc?id=1_3h-L5dKsHgrB8rt8pZ3SVajxRQYtjG8)
- After downloading the textures, extract the contents to your Splinter Cell directory and overwrite all existing files when prompted.

> [!NOTE]
> The PlayStation 3 HD textures originally caused issues with shadows not rendering properly through alpha textures. I’ve recently rebuilt them to fix this problem. However, some of Ubisoft's replacement textures deviate from the original design instead of just increasing resolution.

<img width="3840" height="3240" alt="PS3_Comparison" src="https://github.com/user-attachments/assets/a1ccf32b-1d0a-40cd-b1a7-effc16f9910a"/>
