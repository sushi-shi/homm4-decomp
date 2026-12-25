/* The exports of Mss32.dll 6.1c, for its import library, as in binkw32.c. Nothing here is code of Miles.
   The functions that mss32.def names are exported without decoration. The DLL does not say the bytes of
   their arguments in the name: they are what the functions take off the stack, and for the RIB functions
   also what the header says. */

#define EXPORT __declspec(dllexport) void

EXPORT __stdcall AIL_get_preference(int a) {}
EXPORT __stdcall AIL_lock(void) {}
EXPORT __stdcall AIL_unlock(void) {}
EXPORT __stdcall AIL_lock_mutex(void) {}
EXPORT __stdcall AIL_unlock_mutex(void) {}
EXPORT __stdcall AIL_get_timer_highest_delay(void) {}
EXPORT __stdcall DllMain(int a, int b, int c) {}
EXPORT __stdcall AIL_ms_count(void) {}
EXPORT __stdcall AIL_us_count(void) {}
EXPORT __stdcall AIL_MMX_available(void) {}
EXPORT __cdecl AIL_debug_printf(char const* format, ...) {}
EXPORT __stdcall AIL_startup(void) {}
EXPORT __stdcall AIL_shutdown(void) {}
EXPORT __stdcall AIL_HWND(void) {}
EXPORT __stdcall AIL_mem_alloc_lock(int a) {}
EXPORT __stdcall AIL_mem_free_lock(int a) {}
EXPORT __stdcall AIL_set_preference(int a, int b) {}
EXPORT __stdcall AIL_last_error(void) {}
EXPORT __stdcall AIL_set_error(int a) {}
EXPORT __stdcall AIL_delay(int a) {}
EXPORT __stdcall AIL_background(void) {}
EXPORT __stdcall AIL_register_timer(int a) {}
EXPORT __stdcall AIL_set_timer_user(int a, int b) {}
EXPORT __stdcall AIL_set_timer_period(int a, int b) {}
EXPORT __stdcall AIL_set_timer_frequency(int a, int b) {}
EXPORT __stdcall AIL_set_timer_divisor(int a, int b) {}
EXPORT __stdcall AIL_start_timer(int a) {}
EXPORT __stdcall AIL_start_all_timers(void) {}
EXPORT __stdcall AIL_stop_timer(int a) {}
EXPORT __stdcall AIL_stop_all_timers(void) {}
EXPORT __stdcall AIL_release_timer_handle(int a) {}
EXPORT __stdcall AIL_release_all_timers(void) {}
EXPORT __stdcall AIL_open_digital_driver(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_close_digital_driver(int a) {}
EXPORT __stdcall AIL_waveOutOpen(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_waveOutClose(int a) {}
EXPORT __stdcall AIL_digital_handle_release(int a) {}
EXPORT __stdcall AIL_digital_handle_reacquire(int a) {}
EXPORT __stdcall AIL_open_input(int a) {}
EXPORT __stdcall AIL_close_input(int a) {}
EXPORT __stdcall AIL_get_input_info(int a) {}
EXPORT __stdcall AIL_set_input_state(int a, int b) {}
EXPORT __stdcall AIL_digital_CPU_percent(int a) {}
EXPORT __stdcall AIL_digital_latency(int a) {}
EXPORT __stdcall AIL_allocate_sample_handle(int a) {}
EXPORT __stdcall AIL_allocate_file_sample(int a, int b, int c) {}
EXPORT __stdcall AIL_release_sample_handle(int a) {}
EXPORT __stdcall AIL_init_sample(int a) {}
EXPORT __stdcall AIL_set_sample_file(int a, int b, int c) {}
EXPORT __stdcall AIL_set_named_sample_file(int a, int b, int c, int d, int e) {}
EXPORT __stdcall AIL_set_sample_processor(int a, int b, int c) {}
EXPORT __stdcall AIL_set_stream_processor(int a, int b, int c) {}
EXPORT __stdcall AIL_set_DLS_processor(int a, int b, int c) {}
EXPORT __stdcall AIL_set_digital_driver_processor(int a, int b, int c) {}
EXPORT __stdcall AIL_set_sample_address(int a, int b, int c) {}
EXPORT __stdcall AIL_set_sample_type(int a, int b, int c) {}
EXPORT __stdcall AIL_set_sample_adpcm_block_size(int a, int b) {}
EXPORT __stdcall AIL_start_sample(int a) {}
EXPORT __stdcall AIL_stop_sample(int a) {}
EXPORT __stdcall AIL_resume_sample(int a) {}
EXPORT __stdcall AIL_end_sample(int a) {}
EXPORT __stdcall AIL_set_sample_playback_rate(int a, int b) {}
EXPORT __stdcall AIL_set_sample_volume(int a, int b) {}
EXPORT __stdcall AIL_set_sample_pan(int a, int b) {}
EXPORT __stdcall AIL_set_sample_loop_count(int a, int b) {}
EXPORT __stdcall AIL_set_sample_loop_block(int a, int b, int c) {}
EXPORT __stdcall AIL_sample_status(int a) {}
EXPORT __stdcall AIL_sample_playback_rate(int a) {}
EXPORT __stdcall AIL_sample_volume(int a) {}
EXPORT __stdcall AIL_sample_pan(int a) {}
EXPORT __stdcall AIL_sample_loop_count(int a) {}
EXPORT __stdcall AIL_set_sample_reverb(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_sample_reverb(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_set_digital_master_volume(int a, int b) {}
EXPORT __stdcall AIL_digital_master_volume(int a) {}
EXPORT __stdcall AIL_minimum_sample_buffer_size(int a, int b, int c) {}
EXPORT __stdcall AIL_sample_buffer_ready(int a) {}
EXPORT __stdcall AIL_load_sample_buffer(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_sample_buffer_info(int a, int b, int c, int d, int e) {}
EXPORT __stdcall AIL_sample_granularity(int a) {}
EXPORT __stdcall AIL_set_sample_position(int a, int b) {}
EXPORT __stdcall AIL_sample_position(int a) {}
EXPORT __stdcall AIL_register_SOB_callback(int a, int b) {}
EXPORT __stdcall AIL_register_EOB_callback(int a, int b) {}
EXPORT __stdcall AIL_register_EOS_callback(int a, int b) {}
EXPORT __stdcall AIL_register_EOF_callback(int a, int b) {}
EXPORT __stdcall AIL_set_sample_user_data(int a, int b, int c) {}
EXPORT __stdcall AIL_sample_user_data(int a, int b) {}
EXPORT __stdcall AIL_active_sample_count(int a) {}
EXPORT __stdcall AIL_digital_configuration(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_get_DirectSound_info(int a, int b, int c) {}
EXPORT __stdcall AIL_set_DirectSound_HWND(int a, int b) {}
EXPORT __stdcall AIL_open_XMIDI_driver(int a) {}
EXPORT __stdcall AIL_close_XMIDI_driver(int a) {}
EXPORT __stdcall AIL_midiOutOpen(int a, int b, int c) {}
EXPORT __stdcall AIL_midiOutClose(int a) {}
EXPORT __stdcall AIL_MIDI_handle_release(int a) {}
EXPORT __stdcall AIL_MIDI_handle_reacquire(int a) {}
EXPORT __stdcall AIL_allocate_sequence_handle(int a) {}
EXPORT __stdcall AIL_release_sequence_handle(int a) {}
EXPORT __stdcall AIL_init_sequence(int a, int b, int c) {}
EXPORT __stdcall AIL_start_sequence(int a) {}
EXPORT __stdcall AIL_stop_sequence(int a) {}
EXPORT __stdcall AIL_resume_sequence(int a) {}
EXPORT __stdcall AIL_end_sequence(int a) {}
EXPORT __stdcall AIL_set_sequence_tempo(int a, int b, int c) {}
EXPORT __stdcall AIL_set_sequence_volume(int a, int b, int c) {}
EXPORT __stdcall AIL_set_sequence_loop_count(int a, int b) {}
EXPORT __stdcall AIL_sequence_status(int a) {}
EXPORT __stdcall AIL_sequence_tempo(int a) {}
EXPORT __stdcall AIL_sequence_volume(int a) {}
EXPORT __stdcall AIL_sequence_loop_count(int a) {}
EXPORT __stdcall AIL_set_XMIDI_master_volume(int a, int b) {}
EXPORT __stdcall AIL_XMIDI_master_volume(int a) {}
EXPORT __stdcall AIL_active_sequence_count(int a) {}
EXPORT __stdcall AIL_controller_value(int a, int b, int c) {}
EXPORT __stdcall AIL_channel_notes(int a, int b) {}
EXPORT __stdcall AIL_sequence_position(int a, int b, int c) {}
EXPORT __stdcall AIL_branch_index(int a, int b) {}
EXPORT __stdcall AIL_register_prefix_callback(int a, int b) {}
EXPORT __stdcall AIL_register_trigger_callback(int a, int b) {}
EXPORT __stdcall AIL_register_sequence_callback(int a, int b) {}
EXPORT __stdcall AIL_register_beat_callback(int a, int b) {}
EXPORT __stdcall AIL_register_event_callback(int a, int b) {}
EXPORT __stdcall AIL_register_timbre_callback(int a, int b) {}
EXPORT __stdcall AIL_set_sequence_user_data(int a, int b, int c) {}
EXPORT __stdcall AIL_sequence_user_data(int a, int b) {}
EXPORT __stdcall AIL_register_ICA_array(int a, int b) {}
EXPORT __stdcall AIL_lock_channel(int a) {}
EXPORT __stdcall AIL_release_channel(int a, int b) {}
EXPORT __stdcall AIL_map_sequence_channel(int a, int b, int c) {}
EXPORT __stdcall AIL_true_sequence_channel(int a, int b) {}
EXPORT __stdcall AIL_send_channel_voice_message(int a, int b, int c, int d, int e) {}
EXPORT __stdcall AIL_send_sysex_message(int a, int b) {}
EXPORT __stdcall AIL_create_wave_synthesizer(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_destroy_wave_synthesizer(int a) {}
EXPORT __stdcall AIL_file_error(void) {}
EXPORT __stdcall AIL_file_size(int a) {}
EXPORT __stdcall AIL_file_read(int a, int b) {}
EXPORT __stdcall AIL_file_write(int a, int b, int c) {}
EXPORT __stdcall AIL_WAV_file_write(int a, int b, int c, int d, int e) {}
EXPORT __stdcall AIL_serve(void) {}
EXPORT __stdcall AIL_redbook_open(int a) {}
EXPORT __stdcall AIL_redbook_open_drive(int a) {}
EXPORT __stdcall AIL_redbook_close(int a) {}
EXPORT __stdcall AIL_redbook_eject(int a) {}
EXPORT __stdcall AIL_redbook_retract(int a) {}
EXPORT __stdcall AIL_redbook_status(int a) {}
EXPORT __stdcall AIL_redbook_tracks(int a) {}
EXPORT __stdcall AIL_redbook_track(int a) {}
EXPORT __stdcall AIL_redbook_track_info(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_redbook_id(int a) {}
EXPORT __stdcall AIL_redbook_position(int a) {}
EXPORT __stdcall AIL_redbook_play(int a, int b, int c) {}
EXPORT __stdcall AIL_redbook_stop(int a) {}
EXPORT __stdcall AIL_redbook_pause(int a) {}
EXPORT __stdcall AIL_redbook_resume(int a) {}
EXPORT __stdcall AIL_redbook_volume(int a) {}
EXPORT __stdcall AIL_redbook_set_volume(int a, int b) {}
EXPORT __stdcall AIL_quick_startup(int a, int b, int c, int d, int e) {}
EXPORT __stdcall AIL_quick_shutdown(void) {}
EXPORT __stdcall AIL_quick_handles(int a, int b, int c) {}
EXPORT __stdcall AIL_quick_load(int a) {}
EXPORT __stdcall AIL_quick_load_mem(int a, int b) {}
EXPORT __stdcall AIL_quick_copy(int a) {}
EXPORT __stdcall AIL_quick_unload(int a) {}
EXPORT __stdcall AIL_quick_play(int a, int b) {}
EXPORT __stdcall AIL_quick_halt(int a) {}
EXPORT __stdcall AIL_quick_status(int a) {}
EXPORT __stdcall AIL_quick_load_and_play(int a, int b, int c) {}
EXPORT __stdcall AIL_quick_set_speed(int a, int b) {}
EXPORT __stdcall AIL_quick_set_volume(int a, int b, int c) {}
EXPORT __stdcall AIL_quick_set_reverb(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_open_stream(int a, int b, int c) {}
EXPORT __stdcall AIL_close_stream(int a) {}
EXPORT __stdcall AIL_service_stream(int a, int b) {}
EXPORT __stdcall AIL_start_stream(int a) {}
EXPORT __stdcall AIL_pause_stream(int a, int b) {}
EXPORT __stdcall AIL_set_stream_volume(int a, int b) {}
EXPORT __stdcall AIL_set_stream_pan(int a, int b) {}
EXPORT __stdcall AIL_stream_volume(int a) {}
EXPORT __stdcall AIL_stream_pan(int a) {}
EXPORT __stdcall AIL_set_stream_playback_rate(int a, int b) {}
EXPORT __stdcall AIL_stream_playback_rate(int a) {}
EXPORT __stdcall AIL_stream_loop_count(int a) {}
EXPORT __stdcall AIL_set_stream_loop_block(int a, int b, int c) {}
EXPORT __stdcall AIL_set_stream_loop_count(int a, int b) {}
EXPORT __stdcall AIL_stream_status(int a) {}
EXPORT __stdcall AIL_set_stream_position(int a, int b) {}
EXPORT __stdcall AIL_stream_position(int a) {}
EXPORT __stdcall AIL_stream_info(int a, int b, int c, int d, int e) {}
EXPORT __stdcall AIL_register_stream_callback(int a, int b) {}
EXPORT __stdcall AIL_auto_service_stream(int a, int b) {}
EXPORT __stdcall AIL_set_stream_user_data(int a, int b, int c) {}
EXPORT __stdcall AIL_stream_user_data(int a, int b) {}
EXPORT __stdcall AIL_set_stream_reverb(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_stream_reverb(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_DLS_open(int a, int b, int c, int d, int e, int f, int g) {}
EXPORT __stdcall AIL_DLS_close(int a, int b) {}
EXPORT __stdcall AIL_DLS_load_file(int a, int b, int c) {}
EXPORT __stdcall AIL_DLS_load_memory(int a, int b, int c) {}
EXPORT __stdcall AIL_DLS_unload(int a, int b) {}
EXPORT __stdcall AIL_DLS_compact(int a) {}
EXPORT __stdcall AIL_DLS_set_reverb(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_DLS_get_reverb(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_DLS_get_info(int a, int b, int c) {}
EXPORT __stdcall AIL_set_sequence_ms_position(int a, int b) {}
EXPORT __stdcall AIL_sequence_ms_position(int a, int b, int c) {}
EXPORT __stdcall AIL_sample_ms_position(int a, int b, int c) {}
EXPORT __stdcall AIL_set_sample_ms_position(int a, int b) {}
EXPORT __stdcall AIL_stream_ms_position(int a, int b, int c) {}
EXPORT __stdcall AIL_set_stream_ms_position(int a, int b) {}
EXPORT __stdcall AIL_quick_set_ms_position(int a, int b) {}
EXPORT __stdcall AIL_quick_ms_position(int a) {}
EXPORT __stdcall AIL_quick_ms_length(int a) {}
EXPORT __stdcall AIL_quick_type(int a) {}
EXPORT __stdcall AIL_MIDI_to_XMI(int a, int b, int c, int d, int e) {}
EXPORT __stdcall AIL_compress_ADPCM(int a, int b, int c) {}
EXPORT __stdcall AIL_decompress_ADPCM(int a, int b, int c) {}
EXPORT __stdcall AIL_WAV_info(int a, int b) {}
EXPORT __stdcall AIL_file_type(int a, int b) {}
EXPORT __stdcall AIL_find_DLS(int a, int b, int c, int d, int e, int f) {}
EXPORT __stdcall AIL_extract_DLS(int a, int b, int c, int d, int e, int f, int g) {}
EXPORT __stdcall AIL_primary_digital_driver(int a) {}
EXPORT __stdcall AIL_enumerate_filters(int a, int b, int c) {}
EXPORT __stdcall AIL_open_filter(int a, int b) {}
EXPORT __stdcall AIL_close_filter(int a) {}
EXPORT __stdcall AIL_enumerate_filter_attributes(int a, int b, int c) {}
EXPORT __stdcall AIL_enumerate_filter_sample_attributes(int a, int b, int c) {}
EXPORT __stdcall AIL_filter_attribute(int a, int b, int c) {}
EXPORT __stdcall AIL_filter_sample_attribute(int a, int b, int c) {}
EXPORT __stdcall AIL_filter_stream_attribute(int a, int b, int c) {}
EXPORT __stdcall AIL_filter_DLS_attribute(int a, int b, int c) {}
EXPORT __stdcall AIL_set_filter_preference(int a, int b, int c) {}
EXPORT __stdcall AIL_set_filter_sample_preference(int a, int b, int c) {}
EXPORT __stdcall AIL_set_filter_stream_preference(int a, int b, int c) {}
EXPORT __stdcall AIL_set_filter_DLS_preference(int a, int b, int c) {}
EXPORT __stdcall AIL_enumerate_3D_providers(int a, int b, int c) {}
EXPORT __stdcall AIL_open_3D_provider(int a) {}
EXPORT __stdcall AIL_close_3D_provider(int a) {}
EXPORT __stdcall AIL_enumerate_3D_provider_attributes(int a, int b, int c) {}
EXPORT __stdcall AIL_enumerate_3D_sample_attributes(int a, int b, int c) {}
EXPORT __stdcall AIL_3D_provider_attribute(int a, int b, int c) {}
EXPORT __stdcall AIL_3D_sample_attribute(int a, int b, int c) {}
EXPORT __stdcall AIL_set_3D_provider_preference(int a, int b, int c) {}
EXPORT __stdcall AIL_set_3D_sample_preference(int a, int b, int c) {}
EXPORT __stdcall AIL_allocate_3D_sample_handle(int a) {}
EXPORT __stdcall AIL_release_3D_sample_handle(int a) {}
EXPORT __stdcall AIL_start_3D_sample(int a) {}
EXPORT __stdcall AIL_stop_3D_sample(int a) {}
EXPORT __stdcall AIL_resume_3D_sample(int a) {}
EXPORT __stdcall AIL_end_3D_sample(int a) {}
EXPORT __stdcall AIL_set_3D_sample_info(int a, int b) {}
EXPORT __stdcall AIL_set_3D_sample_file(int a, int b) {}
EXPORT __stdcall AIL_set_3D_sample_volume(int a, int b) {}
EXPORT __stdcall AIL_set_3D_sample_playback_rate(int a, int b) {}
EXPORT __stdcall AIL_set_3D_sample_offset(int a, int b) {}
EXPORT __stdcall AIL_set_3D_sample_loop_count(int a, int b) {}
EXPORT __stdcall AIL_set_3D_sample_loop_block(int a, int b, int c) {}
EXPORT __stdcall AIL_set_3D_sample_obstruction(int a, int b) {}
EXPORT __stdcall AIL_set_3D_sample_occlusion(int a, int b) {}
EXPORT __stdcall AIL_set_3D_sample_cone(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_set_3D_sample_effects_level(int a, int b) {}
EXPORT __stdcall AIL_register_3D_EOS_callback(int a, int b) {}
EXPORT __stdcall AIL_3D_sample_obstruction(int a) {}
EXPORT __stdcall AIL_3D_sample_occlusion(int a) {}
EXPORT __stdcall AIL_3D_sample_cone(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_3D_sample_effects_level(int a) {}
EXPORT __stdcall AIL_3D_sample_status(int a) {}
EXPORT __stdcall AIL_3D_sample_volume(int a) {}
EXPORT __stdcall AIL_3D_sample_playback_rate(int a) {}
EXPORT __stdcall AIL_3D_sample_offset(int a) {}
EXPORT __stdcall AIL_3D_sample_length(int a) {}
EXPORT __stdcall AIL_3D_sample_loop_count(int a) {}
EXPORT __stdcall AIL_set_3D_sample_distances(int a, int b, int c) {}
EXPORT __stdcall AIL_3D_sample_distances(int a, int b, int c) {}
EXPORT __stdcall AIL_set_3D_user_data(int a, int b, int c) {}
EXPORT __stdcall AIL_3D_user_data(int a, int b) {}
EXPORT __stdcall AIL_active_3D_sample_count(int a) {}
EXPORT __stdcall AIL_3D_room_type(int a) {}
EXPORT __stdcall AIL_set_3D_room_type(int a, int b) {}
EXPORT __stdcall AIL_3D_speaker_type(int a) {}
EXPORT __stdcall AIL_set_3D_speaker_type(int a, int b) {}
EXPORT __stdcall AIL_3D_rolloff_factor(int a) {}
EXPORT __stdcall AIL_set_3D_rolloff_factor(int a, int b) {}
EXPORT __stdcall AIL_3D_doppler_factor(int a) {}
EXPORT __stdcall AIL_set_3D_doppler_factor(int a, int b) {}
EXPORT __stdcall AIL_3D_distance_factor(int a) {}
EXPORT __stdcall AIL_set_3D_distance_factor(int a, int b) {}
EXPORT __stdcall AIL_open_3D_listener(int a) {}
EXPORT __stdcall AIL_close_3D_listener(int a) {}
EXPORT __stdcall AIL_open_3D_object(int a) {}
EXPORT __stdcall AIL_close_3D_object(int a) {}
EXPORT __stdcall AIL_set_3D_position(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_set_3D_velocity(int a, int b, int c, int d, int e) {}
EXPORT __stdcall AIL_set_3D_velocity_vector(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_set_3D_orientation(int a, int b, int c, int d, int e, int f, int g) {}
EXPORT __stdcall AIL_3D_position(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_3D_velocity(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_3D_orientation(int a, int b, int c, int d, int e, int f, int g) {}
EXPORT __stdcall AIL_update_3D_position(int a, int b) {}
EXPORT __stdcall AIL_auto_update_3D_position(int a, int b) {}
EXPORT __stdcall AIL_size_processed_digital_audio(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_process_digital_audio(int a, int b, int c, int d, int e, int f) {}
EXPORT __stdcall AIL_mem_use_malloc(int a) {}
EXPORT __stdcall AIL_mem_use_free(int a) {}
EXPORT __cdecl AIL_sprintf(char const* format, ...) {}
EXPORT __stdcall AIL_request_EOB_ASI_reset(int a, int b) {}
EXPORT __stdcall AIL_set_redist_directory(int a) {}
EXPORT __stdcall AIL_set_file_async_callbacks(int a, int b, int c, int d, int e) {}
EXPORT __stdcall AIL_set_file_callbacks(int a, int b, int c, int d) {}
EXPORT __fastcall stream_background(void) {}
EXPORT __stdcall DLSMSSOpen(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j) {}
EXPORT __stdcall DLSClose(int a, int b) {}
EXPORT __stdcall DLSLoadFile(int a, int b, int c, int d) {}
EXPORT __stdcall DLSLoadMemFile(int a, int b, int c, int d) {}
EXPORT __stdcall DLSGetInfo(int a) {}
EXPORT __stdcall DLSCompactMemory(int a) {}
EXPORT __stdcall DLSUnloadAll(int a, int b) {}
EXPORT __stdcall DLSUnloadFile(int a, int b) {}
EXPORT __stdcall DLSSetAttribute(int a, int b, int c) {}
EXPORT __stdcall DLSMSSGetCPU(int a) {}
EXPORT __stdcall RIB_alloc_provider_handle(int a) {}
EXPORT __stdcall RIB_free_provider_handle(int a) {}
EXPORT __stdcall RIB_load_provider_library(int a) {}
EXPORT __stdcall RIB_free_provider_library(int a) {}
EXPORT __stdcall RIB_provider_library_handle(void) {}
EXPORT __stdcall RIB_register_interface(int a, int b, int c, int d) {}
EXPORT __stdcall RIB_request_interface(int a, int b, int c, int d) {}
EXPORT __stdcall RIB_request_interface_entry(int a, int b, int c, int d, int e) {}
EXPORT __stdcall RIB_unregister_interface(int a, int b, int c, int d) {}
EXPORT __stdcall RIB_enumerate_interface(int a, int b, int c, int d, int e) {}
EXPORT __stdcall RIB_enumerate_providers(int a, int b, int c) {}
EXPORT __stdcall RIB_type_string(int a, int b) {}
EXPORT __stdcall RIB_find_file_provider(int a, int b, int c) {}
EXPORT __stdcall RIB_find_files_provider(int a, int b, int c, int d, int e) {}
EXPORT __stdcall RIB_find_file_dec_provider(int a, int b, int c, int d, int e) {}
EXPORT __stdcall RIB_find_provider(int a, int b, int c) {}
EXPORT __stdcall RIB_load_application_providers(int a) {}
EXPORT __stdcall RIB_set_provider_user_data(int a, int b, int c) {}
EXPORT __stdcall RIB_provider_user_data(int a, int b) {}
EXPORT __stdcall RIB_set_provider_system_data(int a, int b, int c) {}
EXPORT __stdcall RIB_provider_system_data(int a, int b) {}
EXPORT __stdcall RIB_error(void) {}
EXPORT __stdcall AIL_list_MIDI(int a, int b, int c, int d, int e) {}
EXPORT __stdcall AIL_merge_DLS_with_XMI(int a, int b, int c, int d) {}
EXPORT __stdcall AIL_compress_DLS(int a, int b, int c, int d, int e) {}
EXPORT __stdcall AIL_filter_DLS_with_XMI(int a, int b, int c, int d, int e, int f) {}
EXPORT __stdcall AIL_compress_ASI(int a, int b, int c, int d, int e) {}
EXPORT __stdcall AIL_decompress_ASI(int a, int b, int c, int d, int e, int f) {}
EXPORT __stdcall AIL_list_DLS(int a, int b, int c, int d, int e) {}
