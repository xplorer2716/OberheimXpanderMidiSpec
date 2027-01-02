# Puts the style, the libraries and the scripts inside page.html. Called by
# report.cmake with SOURCE_DIR, LIBRARY_DIR and PAGE.

file(READ ${SOURCE_DIR}/page.html page)
file(READ ${SOURCE_DIR}/style.css style)

set(libraries "")
foreach(name echarts elk three)
  file(READ ${LIBRARY_DIR}/${name}.js script)
  string(APPEND libraries "<script>${script}</script>\n")
endforeach()

set(scripts "")
foreach(name model graphs charts map3d app)
  file(READ ${SOURCE_DIR}/${name}.js script)
  string(APPEND scripts "${script}\n")
endforeach()

string(REPLACE "@STYLE@" "${style}" page "${page}")
string(REPLACE "@LIBRARIES@" "${libraries}" page "${page}")
string(REPLACE "@SCRIPTS@" "${scripts}" page "${page}")
file(WRITE ${PAGE} "${page}")
