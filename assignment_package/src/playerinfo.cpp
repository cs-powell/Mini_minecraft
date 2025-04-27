#include "playerinfo.h"
#include "ui_playerinfo.h"

PlayerInfo::PlayerInfo(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::PlayerInfo)
{
    ui->setupUi(this);
    connect(ui->textbox, SIGNAL(returnPressed()), this, SLOT(slot_setTextbox()));
    // connect(this, SIGNAL(sig_sendTextBox(QString)), this, SLOT(slot_setTextbox(QString)));
}

PlayerInfo::~PlayerInfo()
{
    delete ui;
}

void PlayerInfo::slot_setPosText(QString s) {
    ui->posLabel->setText(s);
}

void PlayerInfo::slot_setVelText(QString s) {
    ui->velLabel->setText(s);
}

void PlayerInfo::slot_setAccText(QString s) {
    ui->accLabel->setText(s);
}

void PlayerInfo::slot_setLookText(QString s) {
    ui->lookLabel->setText(s);
}

void PlayerInfo::slot_setChunkText(QString s) {
    ui->chunkLabel->setText(s);
}
void PlayerInfo::slot_setZoneText(QString s) {
    ui->zoneLabel->setText(s);
}

void PlayerInfo::slot_setTextbox() {
    ui->textboxText->setText(ui->textbox->text());
    emit sig_sendText(ui->textbox->text());
}

/* void PlayerInfo::sig_sendText() {
    emit ui->textbox->returnPressed();
} */

