# ADR-DSY-001: Visual token structure

## Status
Accepted

## Context
RQ-DSY-001 and RQ-DSY-002 need colours shared by the style sheet, the SVG drawings, ECharts and three.js, in two themes.

Reconstructed on 2027-01-02 from the source code.

## Decision

### DEC-DSY-001: Custom properties for colour tokens
- **Statement**: The page SHALL use CSS custom properties named by role, with one value for each theme, for its colours.
- **Rationale**: The style and the SVG drawings read them directly; the function `colour` gives them to the libraries that cannot.

### DEC-DSY-002: Redraw on theme change
- **Statement**: The `show` function SHALL apply a full redraw of the view for the change of theme.
- **Rationale**: ECharts and three.js keep the values that they were given.

## Consequences
- A colour changes in one place for the style, the charts and the map.
- The position in the map and the choices of the view are lost when the theme changes.
- Sizes have no token: see section 9 of FTR-DSY-001.

## Alternatives Considered
The project kept no record of the alternatives. Those below are the ones that the code rules out; the reasons are inferred from it.
- Colours repeated in the scripts: two places for each change.
- A style sheet for each theme: every rule would be there twice.

## Diagram

Entities.

```mermaid
classDiagram
  class TokenBlock {
    plane
    surface
    ink
    accent
    series
    negative
  }
  TokenBlock <|-- LightTheme
  TokenBlock <|-- DarkTheme
  StyleRules ..> TokenBlock : var()
  Charts ..> TokenBlock : colour()
  Map ..> TokenBlock : colour()
```

Change of theme.

```mermaid
sequenceDiagram
  participant U as User
  participant T as setTheme
  participant S as show
  participant C as colour
  U->>T: button
  T->>T: data-theme
  U->>S: same click
  S->>C: token names
  C-->>S: values of the new theme
```
