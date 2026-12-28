# tyme 公共源文件清单；供独立构建与下游集成共同引用，避免两处漂移。
set(TYME_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}")
set(TYME_SOURCES
    "${TYME_SOURCE_DIR}/core/core.cpp"
    "${TYME_SOURCE_DIR}/core/loop_types.cpp"
    "${TYME_SOURCE_DIR}/core/util.cpp"
    "${TYME_SOURCE_DIR}/core/nutation2000b.cpp"
    "${TYME_SOURCE_DIR}/calendar/misc.cpp"
    "${TYME_SOURCE_DIR}/calendar/lunar.cpp"
    "${TYME_SOURCE_DIR}/calendar/solar.cpp"
    "${TYME_SOURCE_DIR}/internal/cache.cpp"
    "${TYME_SOURCE_DIR}/bazi/bazi.cpp"
    "${TYME_SOURCE_DIR}/bazi/bazi_shensha.cpp"
    "${TYME_SOURCE_DIR}/culture/optional.cpp"
    "${TYME_SOURCE_DIR}/time/time.cpp"
    "${TYME_SOURCE_DIR}/time/local_time.cpp"
    "${TYME_SOURCE_DIR}/time/tzif.cpp"
    "${TYME_SOURCE_DIR}/time/sidereal.cpp")
