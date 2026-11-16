# Vita Heater v16 design QA

final result: passed

## Source and capture conditions

- Source visual truth: user-supplied `codex-clipboard-a7ea5dd5-28b2-46bf-ae0c-0ba4910556ed.png` (1024×1536), retained as `outputs/evidence/ui-v16/reference.png`.
- Implementation: the same canonical firmware page and generated gzip assets, served by the local preview at `http://127.0.0.1:4196/` in the ChatGPT in-app browser. Preview has a visible test-data/no-device banner. No hardware commands were sent by this preview.
- Main comparison: 440×832 CSS pixels, devicePixelRatio=1, explicit 440×832 screenshot clip. The source Home app-only crop `(20,110,578,1165)` is scaled from 558×1055 to 440×832. Source browser chrome and phone frames are excluded.
- Settings source app crop `(608,82,1005,664)` is compared at 440×645. Advanced source app crop `(608,755,1005,1520)` is compared at 440×832; retained safety/save controls make this page scrollable. Its final interval editor was opened through the visible page to verify reachability above the fixed footer.
- Additional actual browser checks: 390×844 English/light and English/dark, chart expansion and fresh-history empty state. Temporary viewport override reset at the end.
- Early auto-sized 383px capture is excluded from final fidelity judgment; final captures use explicit equal-size clips.

## Evidence

- Full views: `outputs/evidence/ui-v16/comparison-home-final.jpg`, `comparison-settings-final.jpg`, `comparison-advanced-final.jpg`.
- Focused view: `outputs/evidence/ui-v16/comparison-hero-focus.jpg`, comparing title, numeric hierarchy, artwork, badge and measure age.
- Actual implementation: `outputs/evidence/ui-v16/home-final.jpg`, `settings-final.jpg`, `advanced-final.jpg`, `home-english-390.jpg`, `home-dark-390.jpg`, `chart-expanded.jpg`, `history-empty.jpg`.
- The fixture trend and wall-clock labels differ from the mock intentionally. Fidelity assessment concerns chart layout and interaction, not identity of fabricated temperature series. Production history is never populated with fixture readings.

## Comparison history and fixes

1. P2: initial history card, bilingual rule and idle explanatory paragraphs were too tall; connectivity disappeared below the Home viewport. Reduced hero to182px, chart card to approximately188px, auto card to approximately108px and folded routine Settings details. Final Home connectivity and navigation are both visible.
2. P2: bilingual duration units duplicated, and measurement age wrapped across the radiator/overlapped the badge. Units now format separately; measurement age is compact and positioned below a raised badge. Final normalized Home and focused hero captures were inspected after the fixes.
3. P2: normal Settings and calibration guidance dominated the page. Moved explanations into details/help, retaining active errors, stopped-PWM state, saved positions, calibration saving and cancellation. Numeric input remains empty until a manual value is entered.
4. P1 behavior: an unsuccessful quick Off with an unsaved numeric draft could leave the hidden mode as On. Explicit mode intent now tracks returned/recovered runtime mode while preserving numeric drafts. Regression checks cover storage failure and unknown network response.
5. P1 asset: generated brand artwork initially used an unversioned URL after packing. The packer now rewrites every asset URL consistently. Final browser inspection found zero incomplete/broken images; static packaging checks validate all routes and gzip bytes.

## Required fidelity surfaces

- Typography: iOS/system-font stack, large temperature figure, Chinese primary/English secondary, compact row text and readable manual controls. Pure English applies to visible phases, controls, errors and diagnostics; browser-only preview label remains Chinese intentionally.
- Spacing/layout: reference card hierarchy, two manual buttons and fixed three-tab navigation retained. Home fits the normalized phone viewport. Advanced keeps additional functional saving/status controls and scrolls rather than removing them.
- Colors/tokens: pale blue/white surfaces, soft borders/shadows and blue `#3f73ff` primary controls. Separate real light/dark artwork; dark tokens checked in browser.
- Asset fidelity: generated radiator backgrounds and generated transparent heater-house mark are real raster assets; official pinned Tabler subset supplies standard icons. No CSS/SVG drawing substitutes for the supplied custom imagery.
- Copy/content: 19.2°C is correctly labeled an alert setting; strict-below rule replaces the mock's ≤; switches and strategy share confirmed mode. These are accepted functional corrections. No new target-temperature control is implied.

## Interaction verification

- Three tabs, numeric editor, cross-tab unsaved draft, immediate Off while keeping draft, refresh restoring saved numbers, language selector, theme switch, chart expand/close and empty history were exercised in browser.
- A four-cycle preview request was started, navigated to Settings and cancelled there. The preview's returned cancelled state was observed.
- Existing115 plus18 new VM behavior tests pass (133/133). Separate host tests validate control, persistence, history and HTTP handling.
- Browser console warning/error list was empty at the final check. All visible images reported loaded with nonzero natural dimensions.

## Residual limitations / P3

- Standard navigation glyphs and compact bilingual secondary type are close matches rather than pixel-identical copies. Advanced includes the pre-existing save-both-positions flow absent from the mock.
- This report verifies browser UI and simulated interactions. Device upload, iPhone rendering and physical actions are recorded separately; it does not claim a completed real24-hour collection or long-term reliability.

## Implementation checklist

- [x] Reference and actual browser captures compared together at normalized sizes.
- [x] P0/P1/P2 items fixed, recaptured and inspected.
- [x] Canonical/packed JS and CSS, offline asset routes and embedded bytes verified.
- [x] Browser state/appearance/primary interactions checked, console errors checked.
- [x] Device upload and iPhone acceptance recorded separately in `outputs/evidence/v16-runtime-result.json`: user confirmed the three pages, live temperature/history, single/four round trips, cross-tab progress/cancel availability and immediate mode saving. This does not add a real24-hour duration or repeated physical cancellation claim.
