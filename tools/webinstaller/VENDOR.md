# The web installer's modules (D-138)

`fm1pkg.js` and `fm1ota.js` are Felucca's web installer modules, `web/fm1pkg.js` and `web/fm1ota.js` of
[hugelton/Felucca](https://github.com/hugelton/Felucca) at commit `a099e11` (Felucca 1.8.4), GPL-3.0-only,
© 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments. Doinua is GPL-3.0-only too.

| File | Upstream SHA-256 | Changed here |
|---|---|---|
| `fm1pkg.js` | `8a3f06d5d8583c27c5490e3d5f3b9f6035499403ab31433fb3649deb19552c31` | nothing |
| `fm1ota.js` | `4d9fb9962ee0c2ac33e94ffd551eed577776e3705597e422b0eed8be21008c66` | the full identity, as felucca-bsp `tools/fm1_install.py` asks it: `HS_FULL` after an answer of NAME_ and three digits (Doinua is `FM-1_1301`; HS_QUERY gives `FM-1_130`), and the identity read up to its first zero byte. Each change is marked `Doinua (D-138)` |

`index.html` (the page around them) and `make_site.py` are Doinua's. `test_installer.mjs` checks the modules against
felucca-bsp's `fm1_install.py` and against the emulated firmware's own answers (its fake FM-1 follows Felucca's
`web/test_web.mjs`).
