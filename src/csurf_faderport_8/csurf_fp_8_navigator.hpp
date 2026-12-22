#ifndef CSURF_FP_8_NAVIGATOR_H_
#define CSURF_FP_8_NAVIGATOR_H_

#include <map>
#include <vector>
#include <WDL/ptrlist.h>
#include "../shared/csurf_context.hpp"
#include "../shared/csurf_project_state.hpp"
#include "../shared/csurf_reasonus_settings.hpp"

class CSurf_FP_8_Navigator {
    int track_offset = 0;
    NavigatorFilter track_filter;
    CSurf_Context *context;
    ReaSonusSettings *settings = ReaSonusSettings::GetInstance(FP_8);
    ProjectState *project_state = ProjectState::GetInstance();

    WDL_PtrList<MediaTrack> tracks;
    bool has_solo;
    bool has_mute;
    int last_published_offset = -1;
    bool track_touched[16] = {
        false,
        false,
        false,
        false,
        false,
        false,
        false,
        false,
        false,
        false,
        false,
        false,
        false,
        false,
        false,
        false,
    };
    bool multi_select_filter = false;
    std::vector<int> selected_filters;

    // VCA Spill Mode related
    WDL_PtrList<MediaTrack> vca_follow_tracks;
    WDL_PtrList<MediaTrack> vca_lead_tracks;
    MediaTrack *vca_lead_track;
    std::vector<int> vca_lead_groups;
    int vca_lead_offset = 0;

    void UpdateMixerPosition();

    void GetAllVisibleTracks(bool &hasSolo, bool &hasMute);

    void SetTrackUIVisibility(const std::map<int, bool> &visible_tracks) const;

    void HandleAllTracksFilter();

    void HandleTracksWithSendsFilter();

    void HandleTracksWithReceivesFilter();

    void HandleTracksWithHardwareOutputsFilter();

    void HandleTracksWithInstrumentsFilter();

    void HandleTracksWithEffectsFilter();

    void HandleTracksWithMidiFilter();

    void HandleTracksWithAudioFilter();

    void HandleTracksTopFoldersFilter();

    void HandleTracksAllFoldersFilter();

    void HandleTracksAreVcaFilter();

    void HandleTracksCustomFilter(const std::string &filter_key, const bool &project_filter);

    void HandleTrackCustomMultiSelectFilter();

    bool TrackIsInBankTracks(MediaTrack *media_track);

    void PublishOffset();

    /**************************************************************************
    * VCA Spill Mode
    **************************************************************************/
    void SetVcaFollowTracks();

    void SetVcaLeadTracks();

public:
    explicit CSurf_FP_8_Navigator(CSurf_Context *context);

    MediaTrack *GetTrackByIndex(int index);

    WDL_PtrList<MediaTrack> GetBankTracks();

    WDL_PtrList<MediaTrack> GetVcaLeadBankTracks();

    bool IsTrackTouched(const MediaTrack *media_track, int is_pan);

    void SetOffset(int offset);

    [[nodiscard]] int GetOffset() const;

    void SetOffsetByTrack(MediaTrack *media_track);

    void IncrementOffset(int count);

    void DecrementOffset(int count);

    void HandlePanEncoderChange(int value);

    [[nodiscard]] bool HasTracksWithSolo() const;

    [[nodiscard]] bool HasTracksWithMute() const;

    NavigatorFilter GetTrackFilter() const;

    void SetTrackFilter(NavigatorFilter filter);

    void HandleFilter(NavigatorFilter filter);

    void HandleCustomFilterByKey(const std::string &filter_key, const bool &project_filter);

    void HandleCustomFilterByName(const std::string &filter_name);

    void SetTrackTouched(int index, bool value);

    void SetMultiSelectFilter(bool value);

    bool GetMultiSelectFilter() const;

    void AddFilter(int filter_index);

    void ToggleFilter(int filter_index);

    void RemoveFilter(int filter_index);

    bool HasFilter(int filter_index);

    /**************************************************************************
    * VCA Spill Mode
    **************************************************************************/
    void HandleVcaSpillModeTracks();

    MediaTrack *GetVcaSpillModeLeadTrack() const;

    void IncrementVcaSpillModeOffset(int count);

    void DecrementVcaSpillModeOffset(int count);
};

#endif
