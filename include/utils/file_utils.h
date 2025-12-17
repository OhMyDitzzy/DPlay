#pragma once

#include <string>
#include <vector>

namespace FileUtils {
    std::string getFilename(const std::string& path);
    std::string getBasename(const std::string& path);
    std::string getExtension(const std::string& path);
    std::string getDirname(const std::string& path);
    
    bool fileExists(const std::string& path);
    bool isAudioFile(const std::string& path);
    
    std::vector<std::string> listAudioFiles(const std::string& directory);
    std::vector<std::string> listDirectory(const std::string& directory);
    
    std::string formatTime(int milliseconds);
    std::string formatTimeShort(int milliseconds);
}