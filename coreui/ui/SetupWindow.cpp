// This file is part of the Open Audio Live System project, a live audio environment
// Copyright (c) 2026 - Mathis DELGADO
//
// This project is distributed under the Creative Commons CC-BY-NC-SA licence. https://creativecommons.org/licenses/by-nc-sa/4.0

#include "SetupWindow.h"
#include "ui_SetupWindow.h"


SetupWindow::SetupWindow(ShowManager* sm, SignalWindow* sw, QWidget *parent) :
    QWidget(parent), ui(new Ui::SetupWindow) {
    ui->setupUi(this);
    ui->window_pages->setCurrentIndex(0);
    m_sm = sm;

    setup_add_pipe_page();

    connect(sm, &ShowManager::elem_control_selected, this, [this](QWidget* selected_elem, QString selected_name) {
        ui->window_pages->setCurrentIndex(3); // Index 3 = Element control

        if (m_current_control.has_value()) {
            m_current_control.value()->setParent(nullptr);
        }

        ui->elem_control_pname->setText(selected_name);

        selected_elem->setParent(ui->elem_control_container);
        selected_elem->show();

        m_current_control = selected_elem;
    });

    connect(sm, &ShowManager::peer_change, this, [this](QString peer_name, int peer_id, bool peer_state, NodeTopology topo) {
        if (peer_state) {
            auto* itm = new QTreeWidgetItem{};
            itm->setData(0, 0, peer_name);
            itm->setData(1, 0, peer_id);

            ui->device_tree->addTopLevelItem(itm);

            QString routing_fmt = "%1 (%2) - %3%4";
            uint64_t out_config = topo.phy_out_resmap;
            for (int i = 0; i < topo.phy_in_count + topo.phy_out_count; i++) {
                auto name = routing_fmt
                    .arg(peer_name)
                    .arg(peer_id)
                    .arg(out_config & 0x01 ? "Out " : "In ")
                    .arg(i);

                ui->routing_grid->add_node(
                    name,
                    out_config & 0x01 ? RoutingMode::ROUTING_SINK : RoutingMode::ROUTING_SOURCE,
                    {static_cast<uint8_t>(i), static_cast<uint16_t>(peer_id)}
                );
            }
        } else {
            auto matches = ui->device_tree->findItems(peer_name, Qt::MatchExactly, 0);
            for (auto* m : matches) {
                if (m->data(1, 0).toInt() == peer_id) {
                    ui->device_tree->removeItemWidget(m, 0);
                    delete m;
                }
            }
        }
    });

    connect(ui->btn_add_pipe, &QPushButton::clicked, this, [this]() {
        ui->window_pages->setCurrentIndex(2); // Index 2 = Add Pipe
        reset_pipe_wizard();
    });

    connect(ui->btn_system_view, &QPushButton::clicked, this, [this]() {
        ui->window_pages->setCurrentIndex(1); // Index 1 = system view
    });

    connect(ui->btn_sysview_back, &QPushButton::clicked, this, [this]() {
        ui->window_pages->setCurrentIndex(0); // Index 0 = Home page
    });

    connect(ui->elem_control_btn_back, &QPushButton::clicked, this, [this]() {
        ui->window_pages->setCurrentIndex(0); // Index 0 = Home page
    });

    connect(ui->btn_routing_back, &QPushButton::clicked, this, [this]() {
        ui->window_pages->setCurrentIndex(0);
    });

    connect(ui->btn_new_show, &QPushButton::clicked, this, [this, sw]() {
        m_sm->new_show(sw);
    });

    connect(ui->btn_routing, &QPushButton::clicked, this, [this]() {
        ui->window_pages->setCurrentIndex(4); // Index 4 = Routing view
    });

    connect(ui->btn_save_show, &QPushButton::clicked, this, [this]() {
        auto show = m_sm->serialize_show();
        QJsonDocument doc{show};
        std::cout << doc.toJson().toStdString() << std::endl;
    });

    connect(m_sm, &ShowManager::pipe_added, this, [this](PipeVisualizer* viz) {
        QString fmt_name = QString("DSP (%1, %2) - %3")
            .arg(viz->get_host())
            .arg(viz->get_channel())
            .arg(viz->get_name());

        auto mode = PipeDesc::is_bus(viz->get_pipe_desc()) ? RoutingMode::ROUTING_SOURCE : RoutingMode::ROUTING_SINK;

        ui->routing_grid->add_node(
            fmt_name,
            mode,
{viz->get_channel(), viz->get_host()}
        );
    });

    connect(ui->routing_grid, &RoutingGridWidget::try_create_route, this, [this](const RouteNode& from, const RouteNode& to) {
        std::cout << "Trying to make route " << (int)from.channel << ", " << (int)from.uid << " --> " << (int)to.channel << ", " << (int)to.uid << std::endl;
        if (m_sm->create_global_route(from, to)) {
            ui->routing_grid->validate_route(from, to);
        }
    });

    connect(ui->routing_grid, &RoutingGridWidget::try_move_route, this, [this](const RouteNode& to, const RouteNode& old_source, const RouteNode& new_source) {
        std::cout << "Trying to move route " << (int)old_source.channel << ", " << (int)old_source.uid;
        std::cout << " --> " << (int)to.channel << ", " << (int)to.uid;
        std::cout << " to new source : " << (int)new_source.channel << ", " << (int)new_source.uid << std::endl;

        if (m_sm->move_global_route(to, old_source, new_source)) {
            ui->routing_grid->validate_route(new_source, to);
        }
    });

    connect(m_sm->get_dsp_manager(), &DSPManager::global_routing_success, this, [this](const RouteNode& from, const RouteNode& to) {
        ui->routing_grid->validate_route(from, to);
    });
}

SetupWindow::~SetupWindow() {
    delete ui;
}

void SetupWindow::reset_pipe_wizard() {
    ui->new_pipe_count->setValue(1);
    ui->new_pipe_template->setCurrentIndex(0);
    ui->new_pipe_name->setText("PIPE");
}

std::optional<PipeDesc *> SetupWindow::desc_from_template_combobox() {
    auto pipeline = m_sm->get_dsp_manager()->get_template_components(ui->new_pipe_template->currentText().toStdString());
    if (!pipeline.has_value()) {
        std::cerr << "Failed to fetch pipeline template elements" << std::endl;
        return {};
    }

    auto pipe_desc = m_sm->get_dsp_manager()->construct_pipeline_desc(pipeline.value());
    if (!pipe_desc.has_value()) {
        std::cerr << "Failed to construct pipeline visualizer" << std::endl;
        return {};
    }

    return pipe_desc;
}


void SetupWindow::setup_add_pipe_page() {
    m_pipe_wiard_viz = new PipeVisualizer{"", 0};
    m_pipe_wiard_viz->set_pipe_name("PREVIEW");

    ui->pipe_cfg_layout->insertWidget(0, m_pipe_wiard_viz);

    auto pipe_templates = m_sm->get_dsp_manager()->get_pipe_templates();
    for (auto& preset : pipe_templates) {
        ui->new_pipe_template->addItem(QString::fromStdString(preset));
    }

    connect(ui->new_pipe_template, &QComboBox::currentIndexChanged, this, [this]() {
        auto pipe_desc = desc_from_template_combobox();

        if (pipe_desc.has_value()) {
            m_pipe_wiard_viz->set_pipe_content(pipe_desc.value());
            ui->new_pipe_ok->setEnabled(true);
        } else {
            QMessageBox::warning(this, "ERROR", "Failed to find pipe template.");
            ui->new_pipe_ok->setEnabled(false);
        }
    });

    connect(ui->new_pipe_ok, &QPushButton::clicked, this, [this]() {
        DSPManager* dsp_mgr = m_sm->get_dsp_manager();

        for (int i = 1; i <= ui->new_pipe_count->value(); i++) {
            auto pipe_desc = desc_from_template_combobox();
            QString pipe_name = ui->new_pipe_name->text();

            // No need to add number if only one pipe is created
            if (ui->new_pipe_count->value() > 1) {
                pipe_name +=  " %1";
                pipe_name = pipe_name.arg(i);
            }

            //m_sm->add_pipe(pipe_desc.value(), pipe_name); // Considered valid because already checked in combo box
            //m_sm->update_page(m_sw);

            // Sync to DSP
            // Optional should contain something. The check has already been done before
            auto pipeline = dsp_mgr->get_template_components(ui->new_pipe_template->currentText().toStdString());
            dsp_mgr->add_pipeline_to_sync_queue(pipeline.value(), pipe_desc.value(), pipe_name);
        }

        dsp_mgr->sync_queue_to_dsp();
    });

    connect(ui->new_pipe_name, &QLineEdit::textChanged, this, [this]() {
        QString name = ui->new_pipe_name->text();
        if (name.isEmpty()) {
            ui->new_pipe_ok->setEnabled(false);
        } else {
            ui->new_pipe_ok->setEnabled(true);
        }

        m_pipe_wiard_viz->set_pipe_name(name);
    });

    connect(ui->new_pipe_cancel, &QPushButton::clicked, this, [this]() {
        // Go back to home page
        ui->window_pages->setCurrentIndex(0);
    });

    // Update UI with preselected pipeline template
    ui->new_pipe_template->currentIndexChanged(0);
}
