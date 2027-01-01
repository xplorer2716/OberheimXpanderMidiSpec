// Pages of the PDF of the README. The text comes from Pandoc, in the file body.typ
// beside this one. Adapted from XplorerEditor, same owner: docs/manual/tools/manual.typ.
#let version = sys.inputs.version
#let ink = rgb("#2b2a28")
#let soft = rgb("#6a6861")
#let accent = rgb("#b8721a")
#let rule = rgb("#c4c1b8")
#let title = "Oberheim Matrix-12 / Xpander MIDI specification"

#set document(title: title, author: "xplorer2716")
#set text(font: "Arimo", size: 9.5pt, fill: ink, lang: "en")
#set par(leading: 0.65em, spacing: 1em)
#set list(spacing: 0.7em)
// Arimo is there without its italic: these texts are told apart by their colour
#show emph: it => text(fill: accent, it.body)
#show link: set text(fill: rgb("#2f74b5"))
#show raw: set text(font: "DejaVu Sans Mono", size: 8pt)
// 100 characters, the width of the display of the viewer, fit on a line
#show raw.where(block: true): it => block(width: 100%, fill: rgb("#f4f2ec"), inset: 7pt, radius: 3pt, text(size: 7.3pt, it))
#show quote.where(block: true): it => block(inset: (left: 1em), stroke: (left: 2pt + rule), it.body)

#set heading(numbering: none)
#show heading.where(level: 1): it => block(above: 2.4em, below: 1.1em, sticky: true, width: 100%,
  stroke: (top: 0.75pt + rule), inset: (top: 1em), text(size: 17pt, fill: accent, it.body))
#show heading.where(level: 2): it => block(above: 1.7em, below: 0.9em, sticky: true, text(size: 13pt, it.body))
#show heading.where(level: 3): it => block(above: 1.5em, below: 0.8em, sticky: true, text(size: 10.5pt, it.body))

#set table(stroke: (x, y) => (bottom: if y == 0 { 1pt + ink } else { 0.5pt + rule }), inset: (x: 5pt, y: 5pt))
#show table.cell.where(y: 0): strong
#show table.cell: set align(left)
#show table.cell: set text(size: 8.5pt)
#show figure.where(kind: table): set align(left)
#show figure.where(kind: table): set block(breakable: true, above: 1.3em, below: 1.3em)

// Cover
#page(paper: "a4", margin: 2.5cm, footer: none)[
  #v(6cm)
  #text(size: 34pt, weight: "bold")[Oberheim \ Matrix-12 / Xpander]
  #v(-0.4em)
  #text(size: 19pt, fill: accent)[MIDI specification]
  #v(1fr)
  #text(size: 10pt, fill: soft)[Version #version \ #link("https://github.com/xplorer2716/OberheimXpanderMidiSpec")]
]

#set page(paper: "a4", margin: (x: 1.9cm, top: 2cm, bottom: 2cm), footer: context [
  #set text(size: 8pt, fill: soft)
  #title, #version #h(1fr) #counter(page).display()
])

#show outline.entry.where(level: 1): set block(above: 1em)
#show outline.entry.where(level: 1): strong
#[#set text(size: 8.8pt); #outline(title: [Contents], depth: 2, indent: 1.2em)]
#pagebreak()

#include "body.typ"
