set(helper_source_files
  parameters.c
  parameters.h
  dirhelper.c
  dirhelper.h
  confighelper.c
  confighelper.h
  orcania/src/orcania.c
  orcania/src/memory.c
  orcania/src/base64.c
  orcania/include/orcania.h
)

include_directories("." "orcania/include")

add_library(helper STATIC ${helper_source_files})

set_property(TARGET helper PROPERTY POSITION_INDEPENDENT_CODE ON)
