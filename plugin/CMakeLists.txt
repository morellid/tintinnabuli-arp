# Thin JUCE wrapper around the core. This directory links JUCE and is AGPLv3
# (see plugin/LICENSE); the core is MIT.
#
# VST3 has no MIDI-effect category, so the plugin is an instrument that outputs
# silent stereo audio and MIDI: in Ableton Live, put it on a MIDI track and set
# another track's "MIDI From" to this track (see README).
option(TINTI_COPY_PLUGIN "Copy the plugin into the system plug-in folder after building" OFF)

juce_add_plugin(TintinnabuliArp
  PRODUCT_NAME "Tintinnabuli Arp"
  COMPANY_NAME "Controtempo"
  BUNDLE_ID "it.controtempo.tintinnabuliarp"
  PLUGIN_MANUFACTURER_CODE Ctmp
  PLUGIN_CODE Tnab
  FORMATS VST3
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT TRUE
  IS_MIDI_EFFECT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  VST3_CATEGORIES Instrument Generator
  COPY_PLUGIN_AFTER_BUILD ${TINTI_COPY_PLUGIN})

target_sources(TintinnabuliArp PRIVATE Processor.cpp Editor.cpp)
target_compile_definitions(TintinnabuliArp PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(TintinnabuliArp
  PRIVATE tinti_core juce::juce_audio_utils juce::juce_audio_processors
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)
