#pragma once

#include <string>
#include <functional>
#include <atomic>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>

enum class PlaybackState {
    STOPPED,
    PLAYING,
    PAUSED
};

class AudioPlayer {
public:
    AudioPlayer();
    ~AudioPlayer();
    
    bool load(const std::string& filepath);
    void play();
    void pause();
    void stop();
    void seek(int position_ms);
    
    int getDuration() const { return duration_ms; }
    int getPosition() const { return position_ms; }
    PlaybackState getState() const { return state; }
    
    void setOnProgressCallback(std::function<void(int, int)> callback);
    void setOnCompleteCallback(std::function<void()> callback);
    
private:
    void initializeEngine();
    void cleanupPlayer();
    void progressThread();
    
    static void playerCallback(SLPlayItf caller, void* context, SLuint32 event);
    static void prefetchCallback(SLPrefetchStatusItf caller, void* context, SLuint32 event);
    
    SLObjectItf engineObject;
    SLEngineItf engineInterface;
    SLObjectItf outputMixObject;
    SLObjectItf playerObject;
    SLPlayItf playInterface;
    SLSeekItf seekInterface;
    
    std::atomic<PlaybackState> state;
    std::atomic<int> duration_ms;
    std::atomic<int> position_ms;
    std::atomic<bool> running;
    
    std::thread progress_thread;
    std::mutex callback_mutex;
    std::condition_variable play_condition;
    
    std::function<void(int, int)> onProgress;
    std::function<void()> onComplete;
    
    std::string current_file;
};