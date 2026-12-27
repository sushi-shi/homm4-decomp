# Runs a program of the platform under a replay, twice, in fresh folders: both runs must print the same and leave the
# same pictures, and if EXPECTED names a file, the first must print what that file says.
#
#   cmake -DPROGRAM=... -DREPLAY=... -DWORK=... [-DEXPECTED=...] [-DDATA=...] [-DARGUMENTS=...] -P replay.cmake
foreach(run 1 2)
  set(folder "${WORK}/${run}")
  file(REMOVE_RECURSE "${folder}")
  file(MAKE_DIRECTORY "${folder}/player" "${folder}/shots" "${folder}/installed/Data" "${folder}/installed/Maps")
  if(NOT DATA)
    set(DATA "${folder}/installed")
  endif()
  execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env
      "HOMM4_DATA=${DATA}" "HOMM4_USER_DATA=${folder}/player" "HOMM4_INPUT_REPLAY=${REPLAY}"
      "HOMM4_SCREENSHOT=${folder}/shots/" SDL_VIDEODRIVER=offscreen SDL_AUDIODRIVER=dummy
      "${PROGRAM}" ${ARGUMENTS}
    OUTPUT_FILE "${folder}/output.txt" ERROR_FILE "${folder}/log.txt" RESULT_VARIABLE status TIMEOUT 600)
  if(NOT status EQUAL 0)
    file(READ "${folder}/log.txt" log)
    message(FATAL_ERROR "run ${run} ended with ${status}:\n${log}")
  endif()
endforeach()
file(GLOB shots RELATIVE "${WORK}/1" "${WORK}/1/shots/*.bmp")
foreach(file output.txt ${shots})
  execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files "${WORK}/1/${file}" "${WORK}/2/${file}" RESULT_VARIABLE differs)
  if(differs)
    message(FATAL_ERROR "the two runs differ in ${file}")
  endif()
endforeach()
if(EXPECTED)
  execute_process(COMMAND "${CMAKE_COMMAND}" -E compare_files --ignore-eol "${WORK}/1/output.txt" "${EXPECTED}" RESULT_VARIABLE differs)
  if(differs)
    message(FATAL_ERROR "${WORK}/1/output.txt is not ${EXPECTED}")
  endif()
endif()
list(LENGTH shots count)
message(STATUS "two equal runs, ${count} screenshots in ${WORK}/1/shots")
