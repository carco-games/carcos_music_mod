#include "music_player.hpp"
#include "Z2DxStreamMgr.hpp"
#include "../defaults/carco_defaults.hpp"
#include "Z2AudioLib/Z2AudioMgr.h"
#include "config.hpp"

std::vector<Entry> queue, history;
uint64_t nextKey{1}, libraryRevision{};
constexpr size_t queueLimit{256}, historyLimit{32};
std::string libraryMessage;
bool advancePending{};
std::string location, message;
uint32_t openRetries{};
int64_t volume{70}, pitch{100}, fadeMs{150}, seekPercent{};
bool picking{}, startPending{}, playing{}, paused{}, duckBgm{false};
double startSeconds{}, positionSeconds{};
constexpr FileFilter filters[]{{"Music (MP3, Ogg Vorbis, FLAC, WAV)", "mp3;ogg;oga;flac;wav"}};
std::unique_ptr<Z2DxTrackFile> musicPlayerTrack;

void getPlayerValue(ModContext*, void* data, UiControlValue* value) {
    switch (static_cast<Control>(reinterpret_cast<uintptr_t>(data))) {
        case Control::Volume:
            value->int_value = volume;
            break;

        case Control::Pitch:
            value->int_value = pitch;
            break;

        case Control::Fade:
            value->int_value = fadeMs;
            break;

        case Control::Position:
            value->int_value = seekPercent;
            break;

        case Control::Loop:
            value->bool_value = Z2DxGetMPShouldLoop();
            break;

        case Control::Duck:
            value->bool_value = duckBgm;
            break;

        default:
            break;
    }
}

void setPlayerValue(ModContext*, void* data, const UiControlValue* value) {
    try {
        Z2DxStream& stream = Z2DxGetMusicPlayerStream();
        
        switch (static_cast<Control>(reinterpret_cast<uintptr_t>(data))) {
            case Control::Volume:
                volume = std::clamp<int64_t>(value->int_value, 0, 200);
                mods::log::debug("Setting volume from {} to {}", stream.getVolume(), volume);
                stream.setVolume(static_cast<float>(volume) / 100.0f);
                break;

            case Control::Pitch:
                pitch = std::clamp<int64_t>(value->int_value, 50, 200);
                mods::log::debug("Setting pitch from {} to {}", stream.getPitch(), pitch);
                stream.setPitch(pitch);
                break;

            case Control::Fade:
                fadeMs = std::clamp<int64_t>(value->int_value, 0, 5000);
                break;

            case Control::Position:
                seekPercent = std::clamp<int64_t>(value->int_value, 0, 100);
                break;

            case Control::Loop:
                Z2DxSetMPShouldLoop(value->bool_value);
                break;

            case Control::Duck:
                duckBgm = value->bool_value;
                break;

            default:
                break;
        }
    } catch (const std::exception& exception) {
        printf("%s\n", exception.what());
    }
}

bool isDisabled(ModContext*, void* data) {
    switch (static_cast<Control>(reinterpret_cast<uintptr_t>(data))) {
        case Control::Choose:
            return picking;
        case Control::AddFile:
        case Control::AddFolder:
            return picking || queue.size() >= queueLimit;
        case Control::Next:
        case Control::ClearQueue:
            return queue.empty();
        case Control::ClearHistory:
            return history.empty();
        case Control::Play:
            return (!Z2DxGetMPTrackFile() && queue.empty()) || playing;
        case Control::Pause:
            return !playing;
        case Control::Stop:
            return !startPending && !advancePending;
        case Control::Restart:
        case Control::Seek:
        case Control::Position:
            return !Z2DxGetMPTrackFile();
        default:
            return false;
    }
}

UiElementHandle addRow(UiElementHandle parent, const char* style = nullptr, UiRowAlign align = UI_ROW_ALIGN_START) {
    UiRowDesc desc = UI_ROW_DESC_INIT;
    desc.align = align;
    UiElementHandle row{};
    check(svc_ui->pane_add_row(mod_ctx, parent, &desc, &row), "Building row");
    if (style) {
        check(svc_ui->elem_set_class(mod_ctx, row, style, true), "Styling row");
    }
    return row;
}

void close_stream() {
    Z2DxGetMusicPlayerStream().endPlayback();
    startPending = false;
}

void stop() {
    close_stream();
    advancePending = false;
    playing = paused = false;
    positionSeconds = startSeconds = 0;
    message.clear();
}

void loadMusicPlayerTrack(const Entry& entry) {
    mods::log::debug("Loading track");
    check(svc_file->check(mod_ctx, entry.location.c_str()), "Accessing music");
    FileStreamHandle file{};
    check(svc_file->open(mod_ctx, entry.location.c_str(), FILE_OPEN_READ, &file), "Opening file");
    uint64_t size{};
    const auto sizeResult = svc_file->size(mod_ctx, file, &size);
    svc_file->close(mod_ctx, file);
    check(sizeResult, "Reading file size");
    if (!size || size > 256u * 1024u * 1024u) {
        throw std::runtime_error{"Choose a non-empty music file smaller than 256 MiB."};
    }

    auto next = std::make_unique<Z2DxTrackFile>();
    check(svc_file->read_all(mod_ctx, entry.location.c_str(), &next->bytes), "Reading music");
    next->decoder.open({static_cast<const std::byte*>(next->bytes.data), next->bytes.size});
    next->name = entry.name;
    next->location = entry.location;
    std::string nextLocation{entry.location};
    stop();
    musicPlayerTrack = std::move(next);
    Z2DxGetMusicPlayerStream().setTrackFile(musicPlayerTrack.get());
    location = std::move(nextLocation);
    seekPercent = 0;
    message.clear();
    mods::log::debug("Loaded track");
}

std::string displayName(const char* selected) {
    std::array<char, 1024> name{};
    check(svc_file->display_name(mod_ctx, selected, name.data(), name.size()), "Reading file name");
    return name.data();
}

struct FolderEntries {
    std::vector<Entry> entries;
    bool limited{};
};

bool supportedName(const std::string& name) {
    const auto dot = name.rfind('.');
    if (dot == std::string::npos) {
        return false;
    }
    
    auto extension = name.substr(dot + 1);
    for (auto& character : extension) {
        character = static_cast<char>(std::tolower(static_cast<unsigned char>(character)));
    }

    return extension == "mp3" || extension == "ogg" || extension == "oga" || extension == "flac" || extension == "wav";
}

void mpListed(ModContext*, const FileEntry* entry, void* data) {
    if (!entry || entry->is_directory || !entry->name || !entry->location || !supportedName(entry->name)) {
        return;
    }
}

bool enqueue(Entry entry) {
    if (queue.size() >= queueLimit) {
        return false;
    }

    entry.key = nextKey++;
    queue.push_back(std::move(entry));
    ++libraryRevision;
    return true;
}

enum class Pick { Open, Enqueue, Folder };

void picked(ModContext*, ModResult result, const char* const* locations, uint32_t count, const char* error, void* data) {
    mods::log::debug("Picked audio file");
    picking = false;
    if (result == MOD_UNAVAILABLE) {
        return;
    }

    try {
        if (result != MOD_OK || !count || !locations || !locations[0]) {
            throw std::runtime_error(error && *error ? error : "Could not select a file");
        }

        const auto mode = static_cast<Pick>(reinterpret_cast<uintptr_t>(data));
        if (mode == Pick::Open) {
            loadMusicPlayerTrack({0, locations[0], displayName(locations[0])});
        } else {
            size_t added{};
            bool limited{};
            if (mode == Pick::Folder) {
                FolderEntries folder{};
                check(svc_file->list(mod_ctx, locations[0], mpListed, &folder), "Reading folder");
                std::sort(folder.entries.begin(), folder.entries.end(),
                    [](const Entry& a, const Entry& b) { return a.name < b.name; });
                limited = folder.limited;
                for (auto& entry : folder.entries) {
                    if (enqueue(std::move(entry))) {
                        ++added;
                    } else {
                        limited = true;
                    }
                }
            } else {
                for (uint32_t i = 0; i < count; ++i) {
                    if (enqueue({0, locations[i], displayName(locations[i])})) {
                        ++added;
                    } else {
                        limited = true;
                    }
                }
            }

            libraryMessage.clear();
            if (limited) {
                libraryMessage = "Queue limitL 256 tracks";
            } else if (mode == Pick::Folder && !added) {
                libraryMessage = "No supported audio files in this folder";
            }
            ++libraryRevision;
        }
    } catch (const std::exception& exception) {
        printf("%s\n", exception.what());
        libraryMessage = exception.what();
        ++libraryRevision;
    }

    mods::log::debug("Finished picked function");
}

void choose(Pick mode) {
    FilePickOptions options = FILE_PICK_OPTIONS_INIT;
    if (mode != Pick::Folder) {
        options.filters = filters;
        options.filter_count = std::size(filters);
        options.default_location = location.empty() ? nullptr : location.c_str();
    }

    auto* data = reinterpret_cast<void*>(static_cast<uintptr_t>(mode));
    check(mode == Pick::Folder ? svc_file->pick_folder(mod_ctx, &options, picked, data) :
        svc_file->pick_file(mod_ctx, &options, picked, data), "Opening file picker");
    picking = true;
}

void startAt(double seconds, bool shouldPlay) {
    Z2DxTrackFile* track = Z2DxGetMPTrackFile();
    if (!track) {
        mods::log::debug("Track is null");
        return;
    }

    close_stream();
    const auto frame = std::min<uint64_t>(static_cast<uint64_t>((std::max)(0.0, seconds) * track->decoder.sample_rate()),
        track->decoder.length_frames() - 1);
    if (!track->decoder.seek(frame)) {
        playing = paused = false;
        throw std::runtime_error{"The decoder could not seek to that position"};
    }

    positionSeconds = startSeconds = double(frame) / track->decoder.sample_rate();
    playing = shouldPlay;
    paused = !shouldPlay;
    Z2DxSetMPWrapped(false);
    startPending = true;
    mods::log::debug("startPending set to true");
    openRetries = 0;
    message.clear();
}

void playQueued(size_t index) {
    if (index >= queue.size()) {
        return;
    }

    Entry entry = std::move(queue[index]);
    queue.erase(queue.begin() + index);
    ++libraryRevision;
    advancePending = false;

    try {
        loadMusicPlayerTrack(entry);
        startAt(0, true);
    } catch (const std::exception& exception) {
        libraryMessage = "Skipped " + entry.name + ": " + exception.what();
        stop();
        message = libraryMessage;
        svc_log->error(mod_ctx, libraryMessage.c_str());
        advancePending = !queue.empty();
    }
}

double duration() {
    Z2DxTrackFile* track = Z2DxGetMPTrackFile();
    return track ? double(track->decoder.length_frames()) / track->decoder.sample_rate() : 0;
}

void musicPlayerPressed(ModContext*, void* data) {
    try {
        Z2DxStream& stream = Z2DxGetMusicPlayerStream();
        switch (static_cast<Control>(reinterpret_cast<uintptr_t>(data))) {
            case Control::Choose:
                choose(Pick::Open);
                break;

            case Control::AddFile:
                choose(Pick::Enqueue);
                break;

            case Control::AddFolder:
                choose(Pick::Folder);
                break;

            case Control::Next:
                playQueued(0);
                break;

            case Control::ClearQueue:
                queue.clear();
                advancePending = false;
                libraryMessage.clear();
                ++libraryRevision;
                break;

            case Control::ClearHistory:
                history.clear();
                libraryMessage.clear();
                ++libraryRevision;
                break;

            case Control::Library:
                openMusicPlayer(mod_ctx, nullptr);
                break;

            case Control::Play:
                if (!Z2DxGetMPTrackFile() && !queue.empty()) {
                    mods::log::debug("Playing queued");
                    playQueued(0);
                    break;
                }

                if (paused) {
                    mods::log::debug("Resuming");
                    // stream.resumePlayback();
                    paused = false;
                    playing = true;
                    message.clear();
                } else if (startPending) {
                    playing = true;
                    paused = false;
                } else {
                    mods::log::debug("Starting at track beginning");
                    startAt(0, true);
                }
                break;

            case Control::Pause:
                // stream.pausePlayback();
                paused = true;
                playing = false;
                message.clear();
                break;

            case Control::Stop:
                stop();
                break;

            case Control::Restart:
                startAt(0, true);
                break;

            case Control::Seek:
                startAt(duration() * seekPercent / 100.0, playing);
                break;

            default:
                break;
        }
    } catch (const std::exception& exception) {
        printf("%s\n", exception.what());
    }

    mods::log::debug("Handled music player press");
}

ModResult addMusicPlayerControl(UiElementHandle pane, Control id, const char* label, UiControlKind kind = UI_CONTROL_BUTTON,
                                int64_t min = 0, int64_t max = 0, int64_t step = 1, const char* suffix = nullptr) {
    UiControlDesc desc = UI_CONTROL_DESC_INIT;
    desc.kind = kind;
    desc.label = label;

    switch (id) {
        case Control::Restart:
            desc.icon = "replay";
            break;

        case Control::Play:
            desc.icon = "play_arrow";
            break;

        case Control::Pause:
            desc.icon = "pause";
            break;

        case Control::Stop:
            desc.icon = "stop";
            break;

        case Control::Next:
            desc.icon = "skip_next";
            break;

        case Control::AddFile:
            desc.icon = "note_add";
            break;

        case Control::AddFolder:
            desc.icon = "create_new_folder";
            break;

        case Control::ClearQueue:
        case Control::ClearHistory:
            desc.icon = "delete";
            break;
            
        default:
            break;
    }

    if (desc.icon != nullptr) {
        desc.kind = UI_CONTROL_ICON_BUTTON;
    }
    desc.user_data = reinterpret_cast<void*>(static_cast<uintptr_t>(id));
    desc.on_pressed = musicPlayerPressed;
    desc.get = getPlayerValue;
    desc.set = setPlayerValue;
    desc.is_disabled = isDisabled;
    desc.min = min;
    desc.max = max;
    desc.step = step;
    desc.suffix = suffix;

    UiElementHandle element{};
    const auto result = svc_ui->pane_add_control(mod_ctx, pane, &desc, &element);
    if (result != MOD_OK) {
        return result;
    }

    const char* style = "music-setting";
    switch (id) {
        case Control::Play:
        case Control::Pause:
        case Control::Stop:
        case Control::Restart:
        case Control::Next:
            style = "music-transport";
            break;
        case Control::Position:
        case Control::Seek:
            style = "music-seek";
            break;
        case Control::Choose:
            style = "music-choose";
            break;
        case Control::AddFile:
            style = "music-add-file";
            break;
        case Control::AddFolder:
            style = "music-add-folder";
            break;
        case Control::ClearQueue:
        case Control::ClearHistory:
            style = "music-clear";
            break;
        case Control::Library:
            style = "music-library-action";
            break;
        default:
            break;
    }

    return svc_ui->elem_set_class(mod_ctx, element, style, true);
}

std::string clock_text(double seconds) {
    const auto total = static_cast<uint64_t>((std::max)(0.0, seconds));
    char text[40]{};
    std::snprintf(text, sizeof(text), "%llu:%02llu", static_cast<unsigned long long>(total / 60),
        static_cast<unsigned long long>(total % 60));
    return text;
}

ModResult updateMusicPlayerView(ModContext*, void* data, ModError*) {
    auto& view = *static_cast<MusicPlayerView*>(data);
    const auto set = [](UiElementHandle element, const std::string& text) {
        return svc_ui->elem_set_text(mod_ctx, element, text.c_str());
    };


    Z2DxTrackFile* track = Z2DxGetMPTrackFile();
    set(view.file, track ? track->name.c_str() : "No music selected");
        // set(view.file, "Test");
    char info[180]{};
    if (track) {
        std::snprintf(info, sizeof(info), "%s · %u Hz · %s · %.1f MiB", track->decoder.format_name(),
            track->decoder.sample_rate(), track->decoder.channels() == 1 ? "Mono" : "Stereo",
            track->bytes.size / 1048576.0);
    } else {
        std::snprintf(info, sizeof(info), "MP3 · Ogg Vorbis · FLAC · WAV");
    }

    set(view.format, info);
    set(view.error, message);
    svc_ui->elem_set_class(mod_ctx, view.error, "music-hidden", message.empty());
    set(view.time, clock_text(positionSeconds) + " / " + clock_text(duration()));
    set(view.next, queue.empty() ? "Queue empty" : "Up next: " + queue.front().name + " · " + std::to_string(queue.size()) + " queued");
    return svc_ui->elem_set_progress(mod_ctx, view.progress, duration() ? std::clamp(positionSeconds / duration(), 0.0, 1.0) : 0);

    return MOD_OK;
}

ModResult buildPlayer(ModContext* mod_ctx, UiWindowHandle window, UiElementHandle left, UiElementHandle right, void* data, ModError* error) {
    try {
        auto& view = *static_cast<MusicPlayerView*>(data);
        view = {};
        check(svc_ui->elem_set_class(mod_ctx, left, "music-player", true), "Styling music player");
        check(svc_ui->elem_set_class(mod_ctx, right, "music-settings", true), "Styling music player settings");
        const auto text = [&](UiElementHandle* element, const char* style) {
            check(svc_ui->pane_add_text(mod_ctx, left, "", element), "Building track info");
            check(svc_ui->elem_set_class(mod_ctx, *element, style, true), "Styling track info");
        };
        check(svc_ui->pane_add_section(mod_ctx, left, "Now Playing"), "Building player");
        text(&view.file, "music-title");
        text(&view.format, "music-detail");
        text(&view.error, "music-error");
        text(&view.time, "music-time");
        check(svc_ui->pane_add_progress(mod_ctx, left, 0, &view.progress), "Building progress");
        const auto transport = addRow(left, "music-transport-row");
        check(addMusicPlayerControl(transport, Control::Restart, "Restart"), "Building playback control: Restart");
        check(addMusicPlayerControl(transport, Control::Play, "Play"), "Building playback control: Play");
        check(addMusicPlayerControl(transport, Control::Pause, "Pause"), "Building playback control: Pause");
        check(addMusicPlayerControl(transport, Control::Stop, "Stop"), "Building playback control: Stop");
        check(addMusicPlayerControl(transport, Control::Next, "Next"), "Building playback control: Next");
        const auto seek = addRow(left, "music-seek-row");
        check(addMusicPlayerControl(seek, Control::Position, "Position", UI_CONTROL_NUMBER, 0, 100, 5, "%"),
            "Building playback control: Position");
        check(addMusicPlayerControl(seek, Control::Seek, "Seek"), "Building playback control: Seek");
        check(addMusicPlayerControl(left, Control::Choose, "Choose audio file..."), "Building playback control: Choose");
        text(&view.next, "music-next");
        const auto actions = addRow(left);
        check(addMusicPlayerControl(actions, Control::AddFile, "Queue file..."), "Building playback control: Add File");
        check(addMusicPlayerControl(actions, Control::AddFolder, "Queue folder..."), "Building playback control: Add Folder");

        // Settings
        check(svc_ui->pane_add_section(mod_ctx, right, "Playback"), "Building settings");
        check(addMusicPlayerControl(right, Control::Volume, "Volume", UI_CONTROL_NUMBER, 0, 200, 5, "%"),
            "Building playback control: Volume");
        check(addMusicPlayerControl(right, Control::Pitch, "Pitch", UI_CONTROL_NUMBER, 50, 200, 5, "%"),
            "Building playback control: Pitch");
        check(addMusicPlayerControl(right, Control::Fade, "Fade time", UI_CONTROL_NUMBER, 0, 5000, 100, " ms"),
            "Building playback control: Fade");
        check(addMusicPlayerControl(right, Control::Loop, "Loop track", UI_CONTROL_TOGGLE), "Building playback control: Loop");
        check(addMusicPlayerControl(right, Control::Duck, "Duck game music", UI_CONTROL_TOGGLE), "Building playback control: Duck");
        return updateMusicPlayerView(mod_ctx, data, nullptr);
    } catch (const std::exception& exception) {
        printf("%s\n", exception.what());
        return MOD_ERROR;
    }
}

void updateMusicPlayer() {
    if (advancePending) {
        advancePending = false;
        playQueued(0);
        return;
    }

    Z2DxStream& stream = Z2DxGetMusicPlayerStream();
    if (startPending && !paused) {
        mods::log::debug("Initializing stream");
        if (Z2DxGetMPTrackFile()) {
            mods::log::debug("Track exists");
        }
        stream.configureMPStream(volume, Z2DxGetMPShouldLoop(), 0, fadeMs); // temp 0
        stream.initPlayback(Z2DxGetMPTrackFile());
        startPending = false;
        message.clear();
    }

    if (stream.isPlaying() && duckBgm) {
        Z2GetAudioMgr()->mSoundMgr.getSeqMgr()->getParams()->moveVolume(0.0f, 0);
    }

    if (stream.isPlaying()) {
        positionSeconds = startSeconds + Z2DxGetMPCurrentFrame() / static_cast<double>(Z2DxGetMPTrackFile()->decoder.sample_rate());

        if (Z2DxGetMPWrapped()) {
            startSeconds = 0.0;
            positionSeconds = std::fmod(positionSeconds, duration());
        } else {
            positionSeconds = (std::min)(positionSeconds, duration());
        }
    }
}

bool checkMpDuck() {
    return duckBgm;
}