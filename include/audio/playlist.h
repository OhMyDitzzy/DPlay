#pragma once

#include <vector>
#include <string>
#include <random>

enum class RepeatMode {
    NONE,
    ONE,
    ALL
};

struct Track {
    std::string filepath;
    std::string title;
    std::string artist;
    int duration;
};

class Playlist {
public:
    Playlist();
    
    void addTrack(const Track& track);
    void clear();
    
    const Track* getCurrentTrack() const;
    const Track* getTrackAt(size_t index) const;
    
    bool next();
    bool previous();
    bool seekTo(size_t index);
    
    void setRepeatMode(RepeatMode mode);
    void setShuffle(bool enabled);
    
    RepeatMode getRepeatMode() const { return repeat_mode; }
    bool isShuffleEnabled() const { return shuffle_enabled; }
    
    size_t getCurrentIndex() const { return current_index; }
    size_t getTrackCount() const { return tracks.size(); }
    
    const std::vector<Track>& getTracks() const { return tracks; }
    
private:
    void updateShuffleOrder();
    size_t getNextIndex() const;
    size_t getPreviousIndex() const;
    
    std::vector<Track> tracks;
    std::vector<size_t> shuffle_order;
    size_t current_index;
    size_t shuffle_position;
    
    RepeatMode repeat_mode;
    bool shuffle_enabled;
    
    std::mt19937 rng;
};