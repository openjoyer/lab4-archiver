add_executable(
    hamarc
    main.cpp
)
target_link_libraries(hamarc hamarc_lib)

target_compile_features(hamarc PRIVATE cxx_std_20)
