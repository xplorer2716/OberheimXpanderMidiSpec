
## Files

- `OberheimXpanderMidiSpec-*.pdf`: the specification, made from the README.
- `XpanderPatchViewer-*-windows-x64.zip`: the viewer. Extract the whole folder: `--html` needs `report.html` next to the program. Nothing else is needed, nor any network: the libraries of the web page (Apache ECharts, elkjs, three.js) are inside `report.html`. Their licences are in the folder `licenses`.

```
XpanderPatchViewer.exe backup.syx --html
```

The program is not signed: Windows may show "Windows protected your PC". Click **More info**, then **Run anyway**.
