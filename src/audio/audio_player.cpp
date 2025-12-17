#include "audio/audio_player.h"

#include <chrono>
#include <sys/stat.h>
#include <thread>
#include <unistd.h>

AudioPlayer::AudioPlayer()
    : engineObject(nullptr), engineInterface(nullptr), outputMixObject(nullptr),
      playerObject(nullptr), playInterface(nullptr), seekInterface(nullptr),
      state(PlaybackState::STOPPED), duration_ms(0), position_ms(0), running(true)
{
  initializeEngine();
  progress_thread = std::thread(&AudioPlayer::progressThread, this);
}

AudioPlayer::~AudioPlayer()
{
  running = false;
  play_condition.notify_all();
  if (progress_thread.joinable())
  {
    progress_thread.join();
  }
  cleanupPlayer();
  if (outputMixObject)
    (*outputMixObject)->Destroy(outputMixObject);
  if (engineObject)
    (*engineObject)->Destroy(engineObject);
}

void AudioPlayer::initializeEngine()
{
  slCreateEngine(&engineObject, 0, nullptr, 0, nullptr, nullptr);
  (*engineObject)->Realize(engineObject, SL_BOOLEAN_FALSE);
  (*engineObject)->GetInterface(engineObject, SL_IID_ENGINE, &engineInterface);
  (*engineInterface)->CreateOutputMix(engineInterface, &outputMixObject, 0, nullptr, nullptr);
  (*outputMixObject)->Realize(outputMixObject, SL_BOOLEAN_FALSE);
}

void AudioPlayer::playerCallback(SLPlayItf caller, void* context, SLuint32 event)
{
  AudioPlayer* player = static_cast<AudioPlayer*>(context);
  if (event & SL_PLAYEVENT_HEADATEND)
  {
    player->state = PlaybackState::STOPPED;
    player->position_ms = 0;
    if (player->onComplete)
    {
      player->onComplete();
    }
  }
}

void AudioPlayer::prefetchCallback(SLPrefetchStatusItf caller, void* context, SLuint32 event)
{
  if (event & SL_PREFETCHEVENT_STATUSCHANGE)
  {
    SLpermille level = 0;
    (*caller)->GetFillLevel(caller, &level);

    // Update duration when prefetch is ready
    AudioPlayer* player = static_cast<AudioPlayer*>(context);
    if (player->playInterface && level > 500)
    { // 50% prefetched
      SLmillisecond dur;
      (*player->playInterface)->GetDuration(player->playInterface, &dur);
      if (dur != SL_TIME_UNKNOWN && dur > 0)
      {
        player->duration_ms = dur;
      }
    }

    if (level == 0)
    {
      SLuint32 status;
      (*caller)->GetPrefetchStatus(caller, &status);
      if (status == SL_PREFETCHSTATUS_UNDERFLOW)
      {
        player->state = PlaybackState::STOPPED;
      }
    }
  }
}

bool AudioPlayer::load(const std::string& filepath)
{
  cleanupPlayer();

  struct stat buffer;
  if (stat(filepath.c_str(), &buffer) != 0)
  {
    return false;
  }

  current_file = filepath;
  std::string uri = "file://" + filepath;

  SLDataLocator_URI locUri = {SL_DATALOCATOR_URI, (SLchar*)uri.c_str()};
  SLDataFormat_MIME formatMime = {SL_DATAFORMAT_MIME, nullptr, SL_CONTAINERTYPE_UNSPECIFIED};
  SLDataSource audioSrc = {&locUri, &formatMime};

  SLDataLocator_OutputMix locOutmix = {SL_DATALOCATOR_OUTPUTMIX, outputMixObject};
  SLDataSink audioSnk = {&locOutmix, nullptr};

  const SLInterfaceID ids[] = {SL_IID_ANDROIDCONFIGURATION, SL_IID_PREFETCHSTATUS, SL_IID_SEEK};
  const SLboolean req[] = {SL_BOOLEAN_TRUE, SL_BOOLEAN_TRUE, SL_BOOLEAN_TRUE};

  (*engineInterface)
      ->CreateAudioPlayer(engineInterface, &playerObject, &audioSrc, &audioSnk, 3, ids, req);

  SLAndroidConfigurationItf androidConfig;
  (*playerObject)->GetInterface(playerObject, SL_IID_ANDROIDCONFIGURATION, &androidConfig);
  SLint32 streamType = SL_ANDROID_STREAM_MEDIA;
  (*androidConfig)
      ->SetConfiguration(androidConfig, SL_ANDROID_KEY_STREAM_TYPE, &streamType, sizeof(SLint32));

  (*playerObject)->Realize(playerObject, SL_BOOLEAN_FALSE);
  (*playerObject)->GetInterface(playerObject, SL_IID_PLAY, &playInterface);
  (*playerObject)->GetInterface(playerObject, SL_IID_SEEK, &seekInterface);

  SLPrefetchStatusItf prefetchInterface;
  (*playerObject)->GetInterface(playerObject, SL_IID_PREFETCHSTATUS, &prefetchInterface);
  (*prefetchInterface)->RegisterCallback(prefetchInterface, prefetchCallback, this);
  (*prefetchInterface)
      ->SetCallbackEventsMask(prefetchInterface,
                              SL_PREFETCHEVENT_FILLLEVELCHANGE | SL_PREFETCHEVENT_STATUSCHANGE);

  (*playInterface)->RegisterCallback(playInterface, playerCallback, this);
  (*playInterface)
      ->SetCallbackEventsMask(playInterface, SL_PLAYEVENT_HEADATEND | SL_PLAYEVENT_HEADSTALLED);

  duration_ms = 0;
  position_ms = 0;
  state = PlaybackState::STOPPED;

  SLmillisecond dur;
  (*playInterface)->GetDuration(playInterface, &dur);
  if (dur != SL_TIME_UNKNOWN && dur > 0)
  {
    duration_ms = dur;
  }
  else
  {
    std::this_thread::sleep_for(std::chrono::milliseconds(200));
    (*playInterface)->GetDuration(playInterface, &dur);
    if (dur != SL_TIME_UNKNOWN && dur > 0)
    {
      duration_ms = dur;
    }
  }

  return true;
}

void AudioPlayer::play()
{
  if (playInterface && state != PlaybackState::PLAYING)
  {
    (*playInterface)->SetPlayState(playInterface, SL_PLAYSTATE_PLAYING);
    state = PlaybackState::PLAYING;

    if (duration_ms == 0)
    {
      SLmillisecond dur;
      (*playInterface)->GetDuration(playInterface, &dur);
      if (dur != SL_TIME_UNKNOWN && dur > 0)
      {
        duration_ms = dur;
      }
    }

    play_condition.notify_one();
  }
}

void AudioPlayer::pause()
{
  if (playInterface && state == PlaybackState::PLAYING)
  {
    (*playInterface)->SetPlayState(playInterface, SL_PLAYSTATE_PAUSED);
    state = PlaybackState::PAUSED;
  }
}

void AudioPlayer::stop()
{
  if (playInterface)
  {
    (*playInterface)->SetPlayState(playInterface, SL_PLAYSTATE_STOPPED);
    state = PlaybackState::STOPPED;
    position_ms = 0;
    seek(0);
  }
}

void AudioPlayer::seek(int pos_ms)
{
  if (seekInterface)
  {
    (*seekInterface)->SetPosition(seekInterface, pos_ms, SL_SEEKMODE_ACCURATE);
    position_ms = pos_ms;
  }
}

void AudioPlayer::progressThread()
{
  while (running)
  {
    std::unique_lock<std::mutex> lock(callback_mutex);
    play_condition.wait_for(lock, std::chrono::milliseconds(100));

    if (!running)
      break;

    if (playInterface)
    {
      if (duration_ms == 0)
      {
        SLmillisecond dur;
        (*playInterface)->GetDuration(playInterface, &dur);
        if (dur != SL_TIME_UNKNOWN && dur > 0)
        {
          duration_ms = dur;
        }
      }

      if (state == PlaybackState::PLAYING)
      {
        SLmillisecond pos;
        (*playInterface)->GetPosition(playInterface, &pos);
        position_ms = pos;

        if (onProgress)
        {
          onProgress(position_ms.load(), duration_ms.load());
        }
      }
    }
  }
}

void AudioPlayer::cleanupPlayer()
{
  if (playerObject)
  {
    if (playInterface)
    {
      (*playInterface)->SetPlayState(playInterface, SL_PLAYSTATE_STOPPED);
    }
    (*playerObject)->Destroy(playerObject);
    playerObject = nullptr;
    playInterface = nullptr;
    seekInterface = nullptr;
  }
}

void AudioPlayer::setOnProgressCallback(std::function<void(int, int)> callback)
{
  std::lock_guard<std::mutex> lock(callback_mutex);
  onProgress = callback;
}

void AudioPlayer::setOnCompleteCallback(std::function<void()> callback)
{
  std::lock_guard<std::mutex> lock(callback_mutex);
  onComplete = callback;
}