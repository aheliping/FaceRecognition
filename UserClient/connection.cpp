#include "connection.h"
#include "ui_connection.h"

connection::connection(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::connection)
{
    ui->setupUi(this);
}

connection::~connection()
{
    delete ui;
}

void connection::on_pushButton_connectto_clicked()
{
    QHostAddress ip = QHostAddress(ui->lineEdit_serIP->text());
    quint16 port = ui->spinBox_serport->value();
    emit comfirm(ip,port);
    this->accept();
}


void connection::on_pushButton_cancelonn_clicked()
{
    this->hide();
}

