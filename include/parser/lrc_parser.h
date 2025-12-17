#pragma once

#include <string>
#include <vector>
#include <map>

struct LyricLine {
    int timestamp_ms;
    std::string text;
};

class LRCParser {
public:
    LRCParser();
    
    bool parse(const std::string& filepath);
    bool parseFromAudioFile(const std::string& audio_filepath);
    
    std::string getCurrentLine(int position_ms) const;
    std::string getNextLine(int position_ms) const;
    std::string getPreviousLine(int position_ms) const;

    int getCurrentLineIndex(int position_ms) const;
    std::vector<LyricLine> getContextLines(int position_ms, int before = 1, int after = 2) const;
    float getLineProgress(int position_ms) const; 
    int getTimeUntilNextLine(int position_ms) const; 
    
    const std::vector<LyricLine>& getLines() const { return lines; }
    
    std::string getMetadata(const std::string& key) const;
    
private:
    int parseTimestamp(const std::string& timestamp);
    std::string findLrcFile(const std::string& audio_filepath);
    
    std::vector<LyricLine> lines;
    std::map<std::string, std::string> metadata;
};