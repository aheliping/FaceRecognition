#include "settings.h"
#include "ui_settings.h"

Settings::Settings(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::Settings)
{
    ui->setupUi(this);

}

Settings::~Settings()
{
    delete ui;
}

void Settings::on_pushButton_ok_clicked()
{
    QHostAddress serverip = QHostAddress(ui->lineEdit_ip->text());
    quint16 serverport = ui->spinBox_port->value();
    this->accept();
    emit comfirm(serverip,serverport);
    status = true;
}


void Settings::on_pushButton_cancel_clicked()
{
    hide();
    status = false;
}

