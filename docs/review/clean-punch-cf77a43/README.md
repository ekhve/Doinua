# Clean Punch browser review

These are all 16 changed frames from [Factory run #716](https://github.com/ekhve/Doinua/actions/runs/47534371647) on `cf77a430b97324e08996fa8ff2271054f2382993`. The current images came from `fm1-emu` running the built Companion firmware. All 16 matched the CI host renders pixel for pixel. The reference column shows the registered frames for that revision.

The [Sound Browser lab](https://github.com/ekhve/Doinua/blob/cf77a430b97324e08996fa8ff2271054f2382993/docs/labs/sound-browser-lab.html) provides the group column, list and selection layout. Its catalog predates this integration. Clean Punch remains the last Bass entry. The current build shows 18 Bass entries, including Basic Bass, and uses the title-case preset labels from Sound Edit.

Outside the Clean Punch frame, thirteen changes are confined to the Bass count and two to the browser’s top count line. Both CPU sweeps and all 980 behavior assertions passed. The screen-reference differences failed the full run. Physical FM-1 testing remains pending.

| Scenario and time | Registered reference | Current `fm1-emu` frame |
| --- | --- | --- |
| `clean_punch` 1700 ms | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_clean_punch_1700.png) | ![Current](clean_punch-1700.png) |
| `coralflower_va` 2860 ms | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_coralflower_va_2860.png) | ![Current](coralflower_va-2860.png) |
| `init_patches` 1450 ms | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_init_patches_1450.png) | ![Current](init_patches-1450.png) |
| `init_patches` 3210 ms | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_init_patches_3210.png) | ![Current](init_patches-3210.png) |
| `init_preset_save` 1400 ms after reboot | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_init_preset_save_reboot_1400.png) | ![Current](init_preset_save-reboot-1400.png) |
| `init_va` 1980 ms | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_init_va_1980.png) | ![Current](init_va-1980.png) |
| `preset_save` 9670 ms | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_preset_save_9670.png) | ![Current](preset_save-9670.png) |
| `preset_save` 10100 ms | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_preset_save_10100.png) | ![Current](preset_save-10100.png) |
| `preset_save` 1670 ms after reboot | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_preset_save_reboot_1670.png) | ![Current](preset_save-reboot-1670.png) |
| `preset_save` 3150 ms after reboot | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_preset_save_reboot_3150.png) | ![Current](preset_save-reboot-3150.png) |
| `preset_save` 3810 ms after reboot | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_preset_save_reboot_3810.png) | ![Current](preset_save-reboot-3810.png) |
| `sound_browser` 1300 ms | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_sound_browser_1300.png) | ![Current](sound_browser-1300.png) |
| `sound_browser` 1900 ms | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_sound_browser_1900.png) | ![Current](sound_browser-1900.png) |
| `sound_browser` 2500 ms | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_sound_browser_2500.png) | ![Current](sound_browser-2500.png) |
| `sound_browser` 5000 ms | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_sound_browser_5000.png) | ![Current](sound_browser-5000.png) |
| `preset_name_style` 1550 ms | ![Reference](https://raw.githubusercontent.com/ekhve/Doinua/cf77a430b97324e08996fa8ff2271054f2382993/factory/approved/companion_preset_name_style_1550.png) | ![Current](preset_name_style-1550.png) |
