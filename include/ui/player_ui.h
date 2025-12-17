#pragma once

#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include "audio/audio_player.h"
#include "audio/playlist.h"
#include "parser/lrc_parser.h"
#include <memory>
#include <atomic>

class PlayerUI {
public:
    PlayerUI(const std::vector<std::string>& audio_files);
    ~PlayerUI();
    
    void run();
    
private:
    void setupComponents();
    void setupCallbacks();
    void updateUI();
    void loadCurrentTrack();
    void handlePlayPause();
    void handleNext();
    void handlePrevious();
    void handleSeek(int direction);
    void toggleRepeat();
    void toggleShuffle();
    
    std::atomic<int> terminal_width;
    std::atomic<int> display_position;
    std::atomic<int> target_position;
    
    ftxui::Element renderUI();
    ftxui::Element renderHeader();
    ftxui::Element renderAlbumSection();
    ftxui::Element renderLyricsSection();
    ftxui::Element renderProgressSection();
    ftxui::Element renderControlsSection();
    ftxui::Element renderPlaylistSection();
    ftxui::Element renderFooter();
    
    std::unique_ptr<AudioPlayer> player;
    std::unique_ptr<Playlist> playlist;
    std::unique_ptr<LRCParser> lyrics;
    
    ftxui::ScreenInteractive screen;
    ftxui::Component main_component;
    
    std::atomic<int> animation_frame;
    std::atomic<int> scroll_offset;
    std::atomic<bool> ui_needs_update;
    
    int current_position;
    int total_duration;
    std::string current_lyric;
    std::string next_lyric;
 
    int current_line_index;
    float line_progress;
    std::vector<LyricLine> context_lines;
    
    bool playing;
    bool show_playlist;
    
    std::thread animation_thread;
    std::atomic<bool> running;
};