// This file is part of the Open Audio Live System project, a live audio environment
// Copyright (c) 2026 - Mathis DELGADO
//
// This project is distributed under the Creative Commons CC-BY-NC-SA licence. https://creativecommons.org/licenses/by-nc-sa/4.0

#ifndef AUDIOROUTERQT_H
#define AUDIOROUTERQT_H

#include <QObject>
#include <QThread>

#include "OpenAudioNetwork/common/AudioRouter.h"
#include "OpenAudioNetwork/common/packet_structs.h"

namespace QtWrapper {

class AudioRouterQt : public QObject, public AudioRouter {

    Q_OBJECT

public:
    AudioRouterQt(uint16_t uid);
    ~AudioRouterQt() override = default;

    bool init_audio_router(std::string eth_interface, std::shared_ptr<NetworkMapper> nmapper);
signals:
    void control_received(ControlPacket pck, LowLatHeader hdr);
    void control_response_received(ControlResponsePacket pck, LowLatHeader hdr);
    void global_routing_success(const RouteNode& from, const RouteNode& to);

private:
    QThread* m_polling_thread;
};

} // QtWrapper

#endif //AUDIOROUTERQT_H
