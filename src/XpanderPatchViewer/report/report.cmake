# Makes report.html next to the program: the page that the option --html fills.
# The style, the scripts and the libraries are all put inside, so that a page works
# alone and without network.
#
# If a version changes here, change it in page.html, and its text in "licenses".
#
# The libraries are downloaded once, in the build folder. Without network, the
# program is built all the same, only --html does not work.

set(REPORT_LIBRARY_DIR ${CMAKE_CURRENT_BINARY_DIR}/libraries)
set(REPORT_IS_READY TRUE)

function(get_report_library name url hash)
  set(path ${REPORT_LIBRARY_DIR}/${name})
  if(EXISTS ${path})
    file(SHA256 ${path} found)
    if(found STREQUAL hash)
      return()
    endif()
  endif()
  file(DOWNLOAD ${url} ${path} TIMEOUT 120)
  file(SHA256 ${path} found)
  if(NOT found STREQUAL hash)
    message(WARNING "${url} was not downloaded, or is not the expected file: the option --html will not work")
    file(REMOVE ${path})
    set(REPORT_IS_READY FALSE PARENT_SCOPE)
  endif()
endfunction()

get_report_library(echarts.js https://cdn.jsdelivr.net/npm/echarts@5.5.1/dist/echarts.min.js
  e84270bd0cd5bdf60fefc26d00c2a391cb2e81f4d26a7a9ee16185a54773a3cf)
get_report_library(elk.js https://cdn.jsdelivr.net/npm/elkjs@0.9.3/lib/elk.bundled.js
  b0745abd7f23cd91690a1587e377edbe19fd7233c783300290936720546216d4)
get_report_library(three.js https://cdn.jsdelivr.net/npm/three@0.159.0/build/three.min.js
  7b1c5d75b28d9de15042e2b374f83566d8c7146697af8fdeb4558b0fb528a585)

if(REPORT_IS_READY)
  add_custom_target(Report ALL
    COMMAND ${CMAKE_COMMAND}
      -DSOURCE_DIR=${CMAKE_CURRENT_SOURCE_DIR}/report
      -DLIBRARY_DIR=${REPORT_LIBRARY_DIR}
      -DPAGE=$<TARGET_FILE_DIR:XpanderPatchViewer>/report.html
      -P ${CMAKE_CURRENT_SOURCE_DIR}/report/bundle.cmake
    COMMENT "Making report.html"
    VERBATIM)
  add_dependencies(Report XpanderPatchViewer)
endif()
