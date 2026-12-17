#ifndef CSURF_CHANNEL_MANAGER_V2_H_
#define CSURF_CHANNEL_MANAGER_V2_H_

#include "csurf_fp_v2_fader_manager.hpp"
#include "csurf_fp_v2_navigator.hpp"
#include "csurf_fp_v2_track.hpp"
#include "../shared/csurf_single_point_automation_item.hpp"

class CSurf_FP_V2_TrackManager {
    CSurf_FP_V2_Navigator *navigator;
    CSurf_FP_V2_FaderManager *fader_manager;
    CSurf_Context *context;
    midi_Output *m_midiout;

    CSurf_FP_V2_Track *track;
    ReaSonusSettings *settings = ReaSonusSettings::GetInstance(FP_V2);
    FaderModeV2 fader_mode;

    DWORD mute_start = 0;
    DWORD solo_start = 0;
    bool hasLastTouchedFxEnabled = false;

    ButtonColor color;

    bool touch_start = false;
    int previous_automation_mode;
    bool force_update = false;

    SinglePointAutomationItem *single_point_automation = nullptr;

protected:
    void GetFaderValue(MediaTrack *media_track, int *faderValue) const;

    bool HasSinglePointAutomation(MediaTrack *media_track, int value, bool last_touched_param) const;

    void HandleSinglePointAutomation(
        MediaTrack *media_track,
        int value,
        const std::string &chunk_name,
        double point_value,
        SinglePointAutomationType spa_type,
        int item_index = -1,
        int sub_item_index = -1
    );

    void CheckFaderMode();

public:
    CSurf_FP_V2_TrackManager(
        CSurf_Context *context,
        CSurf_FP_V2_Navigator *navigator,
        midi_Output *m_midiout);

    ~CSurf_FP_V2_TrackManager() {
        delete navigator;
        delete context;
        delete m_midiout;
    };

    void UpdateTrack();

    void ClearTrack() const;

    void HandleMuteClick(int index, int value);

    void HandleSoloClick(int index, int value);

    void HandleArmClick(int index, int value) const;

    void HandleBypassClick(int index, int value) const;

    void HandleFaderTouch(int value) const;

    void HandleFaderMove(int msb, int lsb) const;
};

#endif
