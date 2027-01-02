# FTR-DSY-001: Web page design system

## Overview
Single source of the visual decisions of the web page of FTR-WEB-001.

Reconstructed on 2027-01-02 from the source code, parsed with tree-sitter: each requirement states what the code does. Priorities are inferred, no earlier document gives them.

## Stakeholders
- **Owner**: xplorer2716, maintainer
- **Consumers**: FTR-WEB-001

---

## Functional Requirements

### RQ-DSY-001: Colour resolution by token
- **Category**: Functional
- **EARS Type**: Ubiquitous
- **Statement**: The page SHALL take each colour from a custom property of `style.css`, except for those recorded in section 9.
- **Rationale**: A colour is changed in one place.
- **Priority**: Must
- **Acceptance Criteria**:
  - **Given** the scripts of the folder report
  - **When** raw colours are searched for
  - **Then** only the recorded exceptions are found
- **Dependencies**: None
- **Implementation**: `:root` in report/style.css; `colour` in report/model.js

### RQ-DSY-002: Theme switching
- **Category**: Functional
- **EARS Type**: Event-driven
- **Statement**: WHEN the theme button is pressed, the page SHALL go from the dark theme, which is the first one shown, to the light one or back, and draw the view again.
- **Rationale**: Charts and the map hold copies of the colours.
- **Priority**: Should
- **Acceptance Criteria**:
  - **Given** a page in the dark theme
  - **When** the button is pressed
  - **Then** the light values of the tokens are used in the whole view
- **Dependencies**: RQ-DSY-001
- **Implementation**: `setTheme`, `show` in report/app.js; `:root[data-theme="dark"]` in report/style.css

---

## Non-Functional Requirements

None.

---

# Design system of the web page

Written from `report/style.css` as it is. The deviations from the AGNOS template are in section 9. The console has two colours only (RQ-CON-008) and is out of scope.

## 1. Principles
- The names and values of the patches are the content: surfaces are plain, colour is kept for data and state.
- The same role has the same token in both themes.
- What is not used in a patch is pale, never hidden.

## 2. Tokens

The module is the block `:root` of `src/XpanderPatchViewer/report/style.css`. A token is a CSS custom property, named by its role: `--ink-2` in the style, `colour("ink-2")` in a script.

### 2.1 Colour

| Token | Role | Light | Dark |
|---|---|---|---|
| `--plane` | page background | `#f9f9f9` | `#0b0b0b` |
| `--surface` | cards, bars, boxes | `#ffffff` | `#191919` |
| `--raised` | hover, groups of buttons | `#f2f2f2` | `#242424` |
| `--ink` | text | `#191919` | `#efefef` |
| `--ink-2` | secondary text | `#666666` | `#9c9c9c` |
| `--grid` | light lines | `#e7e7e7` | `#303030` |
| `--axis` | axes, borders of controls | `#c2c2c2` | `#474747` |
| `--border` | borders of cards | `rgba(11, 11, 11, 0.1)` | `rgba(255, 255, 255, 0.1)` |
| `--accent` | focus, current item | `#257de0` | `#338ced` |
| `--accent-wash` | background of the current item | `rgba(37, 125, 224, 0.1)` | `rgba(51, 140, 237, 0.16)` |
| `--series-1` | first series, positive amount | `#257de0` | `#338ced` |
| `--series-2` | second series | `#f47230` | `#e76624` |
| `--series-3` | third series | `#00b894` | `#00a888` |
| `--negative` | negative amount | `#ec4647` | `#eb6263` |
| `--track` | background of a meter | `#cce3fd` | `#0e3d7e` |
| `--warning` | warning sign | `#fbb315` | `#fbb315` (inherited) |
| `--seq-low`, `--seq-mid`, `--seq-high` | scale of quantities | `#cce3fd`, `#338ced`, `#0e3d7e` | `#0e3d7e`, `#2370cd`, `#cce3fd` |
| `--key-white`, `--key-black` | keys of the keyboard | `#dcdcdc`, `#474747` | `#9c9c9c`, `#303030` |

### 2.2 Typography
Family `system-ui, -apple-system, "Segoe UI", sans-serif`, base 14px / 1.45. Sizes in use, without token: 11, 12, 13, 14, 26 and 30 px.

### 2.3 Spacing
No scale. The cards, rows and pages are spaced by 16 px.

### 2.4 Geometry
Radii in use, without token: 2, 3, 4, 5, 6, 7 and 10 px, 50%. Borders of 1 px. Flat, except the shadow of the tip.

### 2.5 Iconography
Two hand-written SVG drawings: the brand and the warning sign.

### 2.6 Motion
Fade of the diagrams in 0.12 s, and slow turn of the map. Both are off with `prefers-reduced-motion`.

## 3. States

| State | Visual rule |
|---|---|
| Hover | `--raised` or `--accent-wash` as background, or `--accent` as border |
| Focused | outline of 2 px in `--accent` |
| Selected | `--accent-wash` with a bolder text, `--accent` underline for a tab |
| Not used | opacity 0.5 (`.idle`) with the words "not used" or a note |

## 4. Components
Card, tile, chip, meter, signed meter, table, legend, notice, tip, segmented buttons, diagram node and edge, map tag. Each is a class of `style.css`, built by the function of the same purpose in `report/app.js`.

## 5. Layout
Top bar, list on the left, content in a grid of 12 columns. Breakpoints at 1100 px and 760 px.

## 6. Accessibility
Focus is always visible, drawings have labels, each chart of the overview that is hard to read has a table, a negative amount has also a sign. The contrasts were not measured.

## 7. Binding
Style: `var(--name)`. ECharts and three.js cannot read a variable: `colour(name)` of `report/model.js` gives its current value, so `show()` draws the view again when the theme changes.

## 8. Verification
Search of `#rrggbb`, `rgb(` and `0xrrggbb` in `report/*.js`: only the exceptions of section 9 may be found.

## 9. Recorded deviations
- **Two tiers in place of three**: the role tokens hold the raw values, there is no palette under them.
- **Sizes, spacing, radii, durations**: raw values in `style.css`, without token.
- **Raw colours out of the token block**: `#0b0b0b`, mark inside the warning sign (`report/app.js`, `notice`), which must stay dark on `--warning` in both themes; `0xffffff` twice, white lights of the map (`report/map3d.js`, `drawMap`), which are not colours of the page; `rgba(0, 0, 0, 0.16)`, shadow of the tip (`report/style.css`).
- A new visual value goes in the token block first, or is added here with its reason.

## 10. Non-goals
The behaviour of the views belongs to FTR-WEB-001.
