# Sound Edit screen review

These 11 `fm1-emu` captures from [PR #50 at `f1151f6`](https://github.com/ekhve/Doinua/pull/50) have no registered reference yet. The [59 registered approvals](https://github.com/ekhve/Doinua/pull/50#issuecomment-7368425331) remain in scope. This gallery is review evidence.

[Exact Factory capture archive](https://github.com/ekhve/Doinua/actions/runs/47040371629/artifacts/15691275315) · [Local and CI verification](https://github.com/ekhve/Doinua/pull/50#issuecomment-7390160176)

| Firmware capture | Lab comparison |
|---|---|
| **Piano with ARP on** <br> ![Piano with ARP on](piano-voice.png) <br> `companion_arp_sound_edit · 1600 ms` | [Sound Edit Lab · VOICE](https://github.com/ekhve/Doinua/blob/f1151f69d958ab8872cf36d85194e2e4e32d2a30/docs/labs/sound-edit-lab.html). MODE, GLIDE, SLIDE and BEND RANGE match the lab. Piano opens VOICE directly. The previous firmware screenshot below shows the blank OSC page. |
| **Init VA in PRESETS** <br> ![Init VA in PRESETS](init-va.png) <br> `companion_init_va · 1980 ms` | [INIT Lab · PRESETS](https://github.com/ekhve/Doinua/blob/f1151f69d958ab8872cf36d85194e2e4e32d2a30/docs/labs/init-patch-lab.html). The lab shows how to choose an INIT preset using Mini or Juno. The firmware adds Basic and VA in that same group. |
| **Filter envelope** <br> ![Filter envelope](va-fenv.png) <br> `companion_init_va_envelope · 3000 ms` | [Sound Edit Lab · F.ENV](https://github.com/ekhve/Doinua/blob/f1151f69d958ab8872cf36d85194e2e4e32d2a30/docs/labs/sound-edit-lab.html). The curve and ATTACK, DECAY, SUSTAIN and RELEASE controls match the layout. Filter attack is 33 ms. |
| **Amplifier envelope** <br> ![Amplifier envelope](va-aenv.png) <br> `companion_init_va_envelope · 5000 ms` | [Sound Edit Lab · A.ENV](https://github.com/ekhve/Doinua/blob/f1151f69d958ab8872cf36d85194e2e4e32d2a30/docs/labs/sound-edit-lab.html). The separate amplifier page uses the same four controls. Amplifier attack is 1 ms while filter attack is 33 ms. |
| **Amplifier envelope after reboot** <br> ![Amplifier envelope after reboot](va-aenv-reboot.png) <br> `companion_init_va_envelope · reboot 4000 ms` | [Sound Edit Lab · A.ENV](https://github.com/ekhve/Doinua/blob/f1151f69d958ab8872cf36d85194e2e4e32d2a30/docs/labs/sound-edit-lab.html). The saved envelope returns after reboot. The lab demonstrates the layout; the firmware scenario checks recall. |
| **Filter open** <br> ![Filter open](va-filter-open.png) <br> `companion_init_va_filter · 2520 ms` | [Sound Edit Lab · FILTER](https://github.com/ekhve/Doinua/blob/f1151f69d958ab8872cf36d85194e2e4e32d2a30/docs/labs/sound-edit-lab.html). The response graph sits above CUTOFF, RESO, ENV AMT and KEY TRK. The firmware shows native VA cutoff as a percentage; the lab uses frequency. |
| **Filter turned down** <br> ![Filter turned down](va-filter-down.png) <br> `companion_init_va_filter · 4050 ms` | [Sound Edit Lab · FILTER](https://github.com/ekhve/Doinua/blob/f1151f69d958ab8872cf36d85194e2e4e32d2a30/docs/labs/sound-edit-lab.html). Moving K1 changes the response curve. This capture shows native cutoff at 0%. |
| **Save As name editor** <br> ![Save As name editor](va-save-as.png) <br> `companion_init_va_filter · 5520 ms` | [Preset Save Lab · SAVE PRESET](https://github.com/ekhve/Doinua/blob/f1151f69d958ab8872cf36d85194e2e4e32d2a30/docs/labs/preset-save-lab.html). SELECT moves the cursor, K1 changes the character, SAVE confirms, and HOME cancels. The firmware starts with the preset's displayed casing. |
| **Saved filter after reboot** <br> ![Saved filter after reboot](va-filter-reboot.png) <br> `companion_init_va_filter · reboot 3550 ms` | [Sound Edit Lab · FILTER](https://github.com/ekhve/Doinua/blob/f1151f69d958ab8872cf36d85194e2e4e32d2a30/docs/labs/sound-edit-lab.html). Recalling the USER preset restores the edited cutoff of 0%. The lab demonstrates the filter layout. |
| **Preset names in the browser** <br> ![Preset names in the browser](preset-name-browser.png) <br> `companion_preset_name_style · 1550 ms` | [Sound Browser Lab · PRESETS](https://github.com/ekhve/Doinua/blob/f1151f69d958ab8872cf36d85194e2e4e32d2a30/docs/labs/sound-browser-lab.html). The browser keeps group names uppercase and factory preset names in title case. This capture shows LEAD and Sine Solo. |
| **Preset name in EDIT** <br> ![Preset name in EDIT](preset-name-edit.png) <br> `companion_preset_name_style · 3830 ms` | [Sound Edit Lab · OSC](https://github.com/ekhve/Doinua/blob/f1151f69d958ab8872cf36d85194e2e4e32d2a30/docs/labs/sound-edit-lab.html). The same Sine Solo label carries into EDIT above WAVE 1, WAVE 2, DETUNE and MIX. |

### Piano before and after

| Previous firmware | Native Sound Edit |
|---|---|
| ![Piano opened a blank OSC page](piano-previous.png) | ![Piano now opens VOICE](piano-voice.png) |

[Previous firmware capture archive](https://github.com/ekhve/Doinua/actions/runs/47055349856/artifacts/15698768801). Both frames use `companion_arp_sound_edit` at 1600 ms.
