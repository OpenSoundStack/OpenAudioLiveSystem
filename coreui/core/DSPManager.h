// This file is part of the Open Audio Live System project, a live audio environment
// Copyright (c) 2026 - Mathis DELGADO
//
// This project is distributed under the Creative Commons CC-BY-NC-SA licence. https://creativecommons.org/licenses/by-nc-sa/4.0

#ifndef DSPMANAGER_H
#define DSPMANAGER_H

#include <qobject.h>
#include <qqueue.h>

#include "AudioRouterQt.h"
#include "../../plugins/loader/PipeDesc.h"
#include "NetworkConfig.h"

#include "OpenAudioNetwork/common/NetworkMapper.h"
#include "OpenAudioNetwork/peer/peer_conf.h"

struct PendingPipe {
    PipeDesc* desc;
    QString pipe_name;
    uint8_t channel;
    uint16_t host;

    bool ui_already_exists;
    bool unsynced;
    uint16_t pid;
};

class DSPManager : public QObject {

    Q_OBJECT

public:
    DSPManager(std::shared_ptr<NetworkMapper> nmapper);
    ~DSPManager() override = default;

    bool init_dsp_manager(const NetworkConfig& netconfig);

    void add_pipe_template(const std::string& name, std::vector<std::string> content);
    std::vector<std::string> get_pipe_templates();
    std::optional<std::vector<std::string>> get_template_components(const std::string& name);

    std::optional<PipeDesc*> construct_pipeline_desc(const std::vector<std::string>& pipeline);
    std::optional<PipeElemDesc*> construct_pipe_elem_desc(const std::string& pipe_type);
    void register_pipe_desc_type(const std::string& type, std::function<PipeElemDesc*()> callback);

    bool sync_pipe_to_dsp(std::vector<std::string> pipeline, uint16_t pid);
    void sync_queue_to_dsp();
    void add_pipeline_to_sync_queue(const std::vector<std::string>& pipeline, PipeDesc* pdesc, const QString& pipe_name);

    void reset_dsp(uint16_t uid);

    AudioRouter* get_router();
signals:
    void ui_add_pipe(PendingPipe pipe);
    void synced_to_dsp(uint16_t pid);
    void control_changed(ControlPacket control_data);
    void global_routing_success(const RouteNode& source, const RouteNode& dest);

private:
    uint16_t gen_pid();

    QtWrapper::AudioRouterQt* m_router;
    std::shared_ptr<NetworkMapper> m_nmapper;
    NetworkConfig m_netconfig;

    std::unordered_map<std::string, std::vector<std::string>> m_pipe_templates;
    std::unordered_map<std::string, std::function<PipeElemDesc*()>> m_pipe_desc_builder;

    QQueue<std::pair<std::vector<std::string>, PendingPipe>> m_dsp_sync_queue;
    std::unordered_map<uint16_t, PendingPipe> m_pending_desc;

    uint16_t m_pid_tracker;
};



#endif //DSPMANAGER_H
