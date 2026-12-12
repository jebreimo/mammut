juce_add_gui_app(Mammut
    PRODUCT_NAME "Mammut"
    COMPANY_NAME "Notam"
    BUNDLE_ID "no.notam.mammut"
    VERSION ${PROJECT_VERSION}
    ICON_BIG "${PROJECT_SOURCE_DIR}/icons/icon.png"
    DOCUMENT_EXTENSIONS wav aif aiff flac ogg mp3
)

juce_generate_juce_header(Mammut)

target_sources(Mammut PRIVATE
    Main.cpp
    MainComponent.cpp
    MainComponent.h
    Player.cpp
    Player.h
    Prefs.cpp
    Prefs.h
    ProcessRunner.cpp
    ProcessRunner.h
    SpectrumView.cpp
    SpectrumView.h
    TransformPanel.cpp
    TransformPanel.h
)

juce_add_binary_data(MammutResources
    HEADER_NAME BinaryData.h
    NAMESPACE BinaryData
    SOURCES
        ${PROJECT_SOURCE_DIR}/resources/mammut_zerlegen2.jpg
        ${PROJECT_SOURCE_DIR}/resources/mammut_zerlegen3.jpg
        ${PROJECT_SOURCE_DIR}/resources/mammut_zerlegen4.jpg
        ${PROJECT_SOURCE_DIR}/resources/first_run_hint.png
        ${PROJECT_SOURCE_DIR}/resources/startup_sound.ogg
        ${PROJECT_SOURCE_DIR}/doc/mammuthelp.html
)

target_compile_definitions(Mammut PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_USE_OGGVORBIS=1
    JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Mammut,JUCE_PRODUCT_NAME>"
    JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:Mammut,JUCE_VERSION>"
    $<$<PLATFORM_ID:Linux>:JUCE_JACK=1>
)

target_link_libraries(Mammut
    PRIVATE
        mammut::core
        MammutResources
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
